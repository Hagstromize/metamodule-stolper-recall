#pragma once
// Hardware-independent core: slots, recall logic and the MIDI note scheduler.
// No allocation in anything called from the audio thread.
#include <array>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>

namespace StolperRecall
{

enum Lane : unsigned { Kick, Snare, Hihat1, Hihat2, Perc1, Perc2, Shuffle, Feeling, NumLanes };

struct LaneSpec {
	uint8_t channel;	// 0-based MIDI channel
	uint8_t num_values; // choices, not counting "Off"
};

// Channels as listed in the Stolperbeats manual ("MIDI Select Pattern")
inline constexpr std::array<LaneSpec, NumLanes> Lanes{{
	{0, 24},
	{1, 24},
	{2, 24},
	{3, 24},
	{4, 24},
	{5, 24},
	{7, 7},	 // Ch 8: shuffle
	{8, 16}, // Ch 9: 4 feelings x 4 timings
}};

inline constexpr unsigned NumSlots = 32;
inline constexpr unsigned BankSteps = 1000;

struct Preset {
	std::array<uint8_t, NumLanes> values{}; // 0 = Off (send nothing), 1..N = choice
	uint16_t bank = 0;						// 0..BankSteps => 0..5V
	bool used = false;
};

struct Event {
	uint8_t status, data0, data1;
};

class Engine {
public:
	enum class Status : uint8_t { Ready, Edited, Loaded, Stored, Empty, Cleared };

	static constexpr unsigned NoteTicks = 20; // note length in ms
	static constexpr int AnyChannel = -1;

	Preset live{};
	unsigned slot = 0;
	int pc_channel = AnyChannel; // 0-15, or AnyChannel
	bool ignore_repeats = true;

	// ---- editing ----

	void select_slot(unsigned s) {
		if (s < NumSlots && s != slot) {
			slot = s;
			status_ = slots_[s].used ? Status::Ready : Status::Empty;
		}
	}

	// Changes one value. `send` auditions it right away.
	void set_value(unsigned lane, unsigned value, bool send) {
		if (lane >= NumLanes || value > Lanes[lane].num_values || live.values[lane] == value)
			return;
		live.values[lane] = value;
		status_ = Status::Edited;
		if (send && value > 0)
			pending_[lane] = true;
	}

	void set_bank(unsigned bank) {
		bank = bank > BankSteps ? BankSteps : bank;
		if (live.bank != bank) {
			live.bank = bank;
			status_ = Status::Edited;
		}
	}

	void store() {
		slots_[slot] = live;
		slots_[slot].used = true;
		status_ = Status::Stored;
	}

	void clear() {
		slots_[slot] = {};
		last_recalled_ = -1;
		status_ = Status::Cleared;
	}

	// Loads the selected slot and sends it. An empty slot changes nothing.
	bool recall() {
		if (!slots_[slot].used) {
			status_ = Status::Empty;
			last_recalled_ = -1;
			return false;
		}
		live = slots_[slot];
		for (unsigned i = 0; i < NumLanes; i++)
			pending_[i] = live.values[i] > 0;
		last_recalled_ = slot;
		status_ = Status::Loaded;
		return true;
	}

	void program_change(uint8_t channel, uint8_t program) {
		if (pc_channel != AnyChannel && channel != pc_channel)
			return;
		last_pc_ = program;
		if (program >= NumSlots)
			return;
		if (ignore_repeats && int(program) == last_recalled_)
			return;
		slot = program;
		recall();
	}

	// ---- MIDI output: call once per millisecond ----

	// Sends at most one message per call, so a DIN port (~1 ms per message) keeps up.
	template<typename Sink>
	void tick(Sink &&send) {
		for (auto &t : off_timer_) {
			if (t > 1)
				t--;
		}
		for (unsigned i = 0; i < NumLanes; i++) {
			// End a note when its time is up, or early if a new one is waiting
			if (off_timer_[i] && (off_timer_[i] == 1 || pending_[i])) {
				send(Event{uint8_t(0x80 | Lanes[i].channel), note_[i], 0});
				off_timer_[i] = 0;
				return;
			}
			if (pending_[i]) {
				pending_[i] = false;
				note_[i] = live.values[i] - 1;
				off_timer_[i] = NoteTicks;
				send(Event{uint8_t(0x90 | Lanes[i].channel), note_[i], 100});
				return;
			}
		}
	}

	bool is_sending() const {
		for (unsigned i = 0; i < NumLanes; i++)
			if (pending_[i] || off_timer_[i])
				return true;
		return false;
	}

	// ---- queries ----

	Status status() const {
		return status_;
	}
	int last_pc() const {
		return last_pc_;
	}
	Preset const &stored(unsigned s) const {
		return slots_[s < NumSlots ? s : 0];
	}
	void set_loaded_state_status() {
		status_ = slots_[slot].used ? Status::Ready : Status::Empty;
	}

	// ---- state: "SR1 <pc channel> <ignore repeats>;" then "<slot> <8 values> <bank>;" per used slot ----

	std::string save(bool clock_thru) const {
		std::string s = "SR1 " + std::to_string(pc_channel) + (ignore_repeats ? " 1" : " 0") + (clock_thru ? " 1;" : " 0;");
		for (unsigned i = 0; i < NumSlots; i++) {
			if (!slots_[i].used)
				continue;
			s += std::to_string(i);
			for (auto v : slots_[i].values)
				s += " " + std::to_string(unsigned(v));
			s += " " + std::to_string(unsigned(slots_[i].bank)) + ";";
		}
		return s;
	}

	// Always ends in a valid state: unreadable records are skipped.
	void load(std::string_view text, bool &clock_thru) {
		slots_ = {};
		pc_channel = AnyChannel;
		ignore_repeats = true;
		clock_thru = false;
		last_recalled_ = -1;
		last_pc_ = -1;
		if (text.substr(0, 4) == "SR1 ") {
			text.remove_prefix(4);
			std::array<int, 10> f{};
			bool header = true;
			while (!text.empty()) {
				auto end = text.find(';');
				if (end == std::string_view::npos)
					break; // cut off: ignore the incomplete record
				auto n = parse_ints(text.substr(0, end), f);
				text.remove_prefix(end + 1);
				if (header) {
					header = false;
					if (n == 3) {
						pc_channel = (f[0] >= 0 && f[0] < 16) ? f[0] : AnyChannel;
						ignore_repeats = f[1] != 0;
						clock_thru = f[2] != 0;
					}
				} else if (n == 10) {
					load_slot(f);
				}
			}
		}
		set_loaded_state_status();
	}

private:
	void load_slot(std::array<int, 10> const &f) {
		if (f[0] < 0 || f[0] >= int(NumSlots))
			return;
		Preset p;
		for (unsigned i = 0; i < NumLanes; i++) {
			if (f[i + 1] < 0 || f[i + 1] > Lanes[i].num_values)
				return;
			p.values[i] = f[i + 1];
		}
		if (f[9] < 0 || f[9] > int(BankSteps))
			return;
		p.bank = f[9];
		p.used = true;
		slots_[f[0]] = p;
	}

	// Returns the number of integers, or 0 if there is anything else in the text
	static unsigned parse_ints(std::string_view t, std::array<int, 10> &out) {
		unsigned n = 0;
		size_t i = 0;
		while (i < t.size()) {
			if (t[i] == ' ') {
				i++;
				continue;
			}
			bool neg = t[i] == '-';
			if (neg)
				i++;
			int v = 0, digits = 0;
			while (i < t.size() && t[i] >= '0' && t[i] <= '9' && digits < 6) {
				v = v * 10 + (t[i++] - '0');
				digits++;
			}
			if (!digits || n >= out.size() || (i < t.size() && t[i] != ' '))
				return 0;
			out[n++] = neg ? -v : v;
		}
		return n;
	}

	std::array<Preset, NumSlots> slots_{};
	std::array<bool, NumLanes> pending_{};
	std::array<uint8_t, NumLanes> note_{};
	std::array<uint8_t, NumLanes> off_timer_{}; // 0 = no note sounding
	int last_recalled_ = -1;
	int last_pc_ = -1;
	Status status_ = Status::Empty;
};

} // namespace StolperRecall
