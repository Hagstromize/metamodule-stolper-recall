#pragma once
#include "CoreModules/CoreHelper.hh"
#include "CoreModules/CoreProcessor.hh"
#include "CoreModules/context_menu.hh"
#include "midi/midi_in.hh"
#include "midi/midi_out.hh"
#include "recall_engine.hh"
#include "stolper_recall_info.hh"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

class StolperRecallModule : public CoreProcessor, MetaModule::CoreHelper<StolperRecallInfo> {
	using enum StolperRecallInfo::Elem;
	using Engine = StolperRecall::Engine;

	static constexpr int FirstLaneParam = param_idx<KickKnob>;

public:
	void update() override {
		if (clear_requested_.exchange(false))
			engine_.clear();

		MetaModule::MidiMessage msg;
		while (midi_in_.pop_message(&msg))
			handle_midi(msg);

		if (++tick_phase_ >= samples_per_tick_) {
			tick_phase_ = 0;
			if (startup_ticks_)
				startup_ticks_--;
			if (light_ticks_)
				light_ticks_--;
			if (!midi_out_.is_queue_full()) {
				engine_.tick([this](StolperRecall::Event e) {
					midi_out_.push_message(MetaModule::MidiMessage{e.status, e.data0, e.data1});
					light_ticks_ = 60;
				});
			}
		}
	}

	void set_samplerate(float sr) override {
		samples_per_tick_ = std::max(1u, unsigned(sr / 1000.f));
	}

	void set_param(int id, float val) override {
		// While a patch loads, the host restores all knobs: accept them silently
		const bool send = startup_ticks_ == 0;

		if (id == param_idx<SlotKnob>) {
			engine_.select_slot(to_step(val, StolperRecall::NumSlots - 1));

		} else if (id >= FirstLaneParam && id < FirstLaneParam + int(StolperRecall::NumLanes)) {
			const unsigned lane = id - FirstLaneParam;
			engine_.set_value(lane, to_step(val, StolperRecall::Lanes[lane].num_values), send);

		} else if (id == param_idx<BankKnob>) {
			engine_.set_bank(to_step(val, StolperRecall::BankSteps));

		} else if (id == param_idx<RecallButton>) {
			if (rising(val > 0.5f, recall_button_))
				engine_.recall();

		} else if (id == param_idx<StoreButton>) {
			if (rising(val > 0.5f, store_button_))
				engine_.store();
		}
	}

	float get_param(int id) const override {
		if (id == param_idx<SlotKnob>)
			return float(engine_.slot) / float(StolperRecall::NumSlots - 1);
		if (id >= FirstLaneParam && id < FirstLaneParam + int(StolperRecall::NumLanes)) {
			const unsigned lane = id - FirstLaneParam;
			return float(engine_.live.values[lane]) / float(StolperRecall::Lanes[lane].num_values);
		}
		if (id == param_idx<BankKnob>)
			return float(engine_.live.bank) / float(StolperRecall::BankSteps);
		if (id == param_idx<RecallButton>)
			return recall_button_ ? 1.f : 0.f;
		if (id == param_idx<StoreButton>)
			return store_button_ ? 1.f : 0.f;
		return 0.f;
	}

	void set_input(int id, float val) override {
		if (id == input_idx<SlotCvIn>) {
			slot_cv_ = val;
		} else if (id == input_idx<RecallTrigIn>) {
			// Schmitt trigger: on above 2 V, off below 0.5 V
			const bool high = trig_high_ ? val > 0.5f : val > 2.f;
			if (rising(high, trig_high_)) {
				if (slot_cv_patched_)
					engine_.select_slot(to_step(slot_cv_ / 10.f, StolperRecall::NumSlots - 1));
				engine_.recall();
			}
		}
	}

	void mark_all_inputs_unpatched() override {
		slot_cv_patched_ = false;
	}
	void mark_input_unpatched(int id) override {
		if (id == input_idx<SlotCvIn>)
			slot_cv_patched_ = false;
		if (id == input_idx<RecallTrigIn>)
			trig_high_ = false;
	}
	void mark_input_patched(int id) override {
		if (id == input_idx<SlotCvIn>)
			slot_cv_patched_ = true;
	}

	float get_output(int id) const override {
		if (id == output_idx<BankCvOut>)
			return 5.f * float(engine_.live.bank) / float(StolperRecall::BankSteps);
		return 0.f;
	}

	float get_led_brightness(int id) const override {
		return (id == light_idx<MidiLight> && light_ticks_) ? 1.f : 0.f;
	}

	size_t get_display_text(int id, std::span<char> text) override {
		if (id != display_idx<Screen> || text.empty())
			return 0;
		char pc[12] = "--";
		if (engine_.last_pc() >= 0)
			std::snprintf(pc, sizeof pc, "%d", engine_.last_pc() + 1);
		char buf[64];
		const int n =
			std::snprintf(buf, sizeof buf, "Slot %u  %s\nPC in: %s", engine_.slot + 1, status_text(engine_.status()), pc);
		return n > 0 ? MetaModule::copy_text({buf, std::min(size_t(n), sizeof buf - 1)}, text) : 0;
	}

	void load_state(std::string_view state) override {
		bool thru = false;
		engine_.load(state, thru);
		clock_thru_ = thru;
		startup_ticks_ = StartupTicks;
	}

	std::string save_state() override {
		return engine_.save(clock_thru_);
	}

	std::vector<MetaModule::ContextMenuItem> menu_items() {
		using Type = MetaModule::ContextMenuItem::Type;
		const auto ch = engine_.pc_channel;
		return {
			{.type = Type::Action, .name = "PC channel", .value_text = ch < 0 ? "Any" : std::to_string(ch + 1)},
			{.type = Type::Checkbox, .name = "Ignore repeated PC", .checked = engine_.ignore_repeats},
			{.type = Type::Checkbox, .name = "Pass MIDI clock", .checked = clock_thru_},
			{.type = Type::Divider},
			{.type = Type::Action, .name = "Clear slot " + std::to_string(engine_.slot + 1)},
		};
	}

	void menu_changed(unsigned index, float value) {
		if (index == 0)
			engine_.pc_channel = engine_.pc_channel >= 15 ? Engine::AnyChannel : engine_.pc_channel + 1;
		else if (index == 1)
			engine_.ignore_repeats = value > 0.5f;
		else if (index == 2)
			clock_thru_ = value > 0.5f;
		else if (index == 4)
			clear_requested_ = true; // done in update(), on the audio thread
	}

private:
	void handle_midi(MetaModule::MidiMessage const &msg) {
		if (msg.is_command<MetaModule::MidiCommand::ProgramChange>()) {
			engine_.program_change(msg.status.channel, msg.pcval());
			return;
		}
		const uint8_t status = msg.status;
		const bool transport = status == 0xF8 || status == 0xFA || status == 0xFB || status == 0xFC;
		if (transport && clock_thru_ && !midi_out_.is_queue_full())
			midi_out_.push_message(MetaModule::MidiMessage{status});
	}

	static unsigned to_step(float val, unsigned max) {
		return unsigned(std::lround(std::clamp(val, 0.f, 1.f) * float(max)));
	}

	static bool rising(bool now, bool &state) {
		const bool rose = now && !state;
		state = now;
		return rose;
	}

	static const char *status_text(Engine::Status s) {
		switch (s) {
			case Engine::Status::Ready: return "ready";
			case Engine::Status::Edited: return "edited";
			case Engine::Status::Loaded: return "LOADED";
			case Engine::Status::Stored: return "STORED";
			case Engine::Status::Empty: return "empty";
			case Engine::Status::Cleared: return "cleared";
		}
		return "";
	}

	static constexpr unsigned StartupTicks = 300; // ms

	Engine engine_;
	MetaModule::MidiInput midi_in_;
	MetaModule::MidiOutput midi_out_;

	unsigned samples_per_tick_ = 48;
	unsigned tick_phase_ = 0;
	unsigned startup_ticks_ = StartupTicks;
	unsigned light_ticks_ = 0;

	float slot_cv_ = 0.f;
	bool slot_cv_patched_ = false;
	bool trig_high_ = false;
	bool recall_button_ = false;
	bool store_button_ = false;
	bool clock_thru_ = false;
	std::atomic<bool> clear_requested_{false};
};
