// Host test: runs the real module class against a fake MIDI port.
#include "stolper_recall.hh"
#include <cstdio>
#include <deque>

static std::deque<MetaModule::MidiMessage> rx, tx;
namespace MetaModule
{
struct MidiInput::Internal {};
struct MidiOutput::Internal {};
MidiInput::MidiInput() = default;
MidiInput::~MidiInput() = default;
bool MidiInput::pop_message(MidiMessage *m) {
	if (rx.empty())
		return false;
	*m = rx.front();
	rx.pop_front();
	return true;
}
MidiOutput::MidiOutput() = default;
MidiOutput::~MidiOutput() = default;
void MidiOutput::push_message(MidiMessage m) {
	tx.push_back(m);
}
bool MidiOutput::is_queue_full() const {
	return false;
}
} // namespace MetaModule

static int failures = 0;
#define CHECK(x) \
	do { if (!(x)) { failures++; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

using M = StolperRecallModule;
enum { Slot, Kick, Snare, HH1, HH2, P1, P2, Shuf, Feel, Bank, Recall, Store };

static void run(M &m, int ms) {
	for (int i = 0; i < ms * 48; i++)
		m.update();
}
static void press(M &m, int b) {
	m.set_param(b, 1.f);
	m.set_param(b, 0.f);
}
static void pc(M &m, int ch, int prog) {
	rx.push_back(MetaModule::MidiMessage(uint8_t(0xC0 | (ch - 1)), uint8_t(prog - 1)));
	run(m, 100);
}
static int ons(int ch = 0) {
	int n = 0;
	for (auto &e : tx)
		n += (uint8_t(e.status) & 0xF0) == 0x90 && (!ch || (uint8_t(e.status) & 15) == ch - 1);
	return n;
}
static int on_note(int ch) {
	int note = -1;
	for (auto &e : tx)
		if (uint8_t(e.status) == (0x90 | (ch - 1)))
			note = e.note();
	return note;
}
static std::string screen(M &m) {
	char b[64];
	return {b, m.get_display_text(1, b)};
}
static void fresh(M &m) {
	rx.clear();
	tx.clear();
	m.set_samplerate(48000);
	m.mark_all_inputs_unpatched();
}
static void fill(M &m, int slot, float kick) {
	m.set_param(Slot, slot / 31.f);
	m.set_param(Kick, kick / 24.f);
	m.set_param(Snare, 3 / 24.f);
	m.set_param(HH1, 4 / 24.f);
	m.set_param(HH2, 5 / 24.f);
	m.set_param(P1, 6 / 24.f);
	m.set_param(P2, 0.f);
	m.set_param(Shuf, 1.f);
	m.set_param(Feel, 1.f);
	m.set_param(Bank, 0.5f);
	press(m, Store);
}

int main() {
	{ // Restoring knobs during patch load is silent; turning one later auditions it
		M m;
		fresh(m);
		m.set_param(Kick, 0.5f);
		run(m, 400);
		CHECK(tx.empty());
		m.set_param(Kick, 1.f);
		run(m, 100);
		CHECK(ons() == 1 && on_note(1) == 23);
		CHECK(tx.size() == 2 && uint8_t(tx[1].status) == 0x80 && tx[1].note() == 23);
		m.set_param(Kick, 0.f); // Off sends nothing
		run(m, 100);
		CHECK(ons() == 1);
	}
	std::string saved;
	{ // Store two slots, recall by PC
		M m;
		fresh(m);
		fill(m, 0, 1);
		fill(m, 4, 24);
		run(m, 500);
		tx.clear();
		pc(m, 3, 5);
		CHECK(ons() == 7); // Perc 2 is Off
		CHECK(on_note(1) == 23 && on_note(2) == 2 && on_note(3) == 3 && on_note(4) == 4 && on_note(5) == 5);
		CHECK(on_note(6) == -1 && on_note(8) == 6 && on_note(9) == 15);
		CHECK(tx.size() == 14); // every on has an off
		CHECK(std::abs(m.get_output(0) - 2.5f) < 0.01f);
		CHECK(screen(m) == "Slot 5  LOADED\nPC in: 5");
		tx.clear();
		pc(m, 3, 5); // repeated
		CHECK(tx.empty());
		press(m, Recall); // manual recall always sends
		run(m, 100);
		CHECK(ons() == 7);
		tx.clear();
		pc(m, 3, 1);
		CHECK(on_note(1) == 0);
		CHECK(std::lround(m.get_param(Slot) * 31) == 0 && std::lround(m.get_param(Kick) * 24) == 1);
		tx.clear();
		pc(m, 3, 9); // empty slot: nothing sent, values stay
		CHECK(tx.empty() && std::lround(m.get_param(Kick) * 24) == 1);
		CHECK(screen(m) == "Slot 9  empty\nPC in: 9");
		pc(m, 3, 100); // out of range
		CHECK(tx.empty() && std::lround(m.get_param(Slot) * 31) == 8);
		pc(m, 3, 1); // back from the empty slot: sends again
		CHECK(ons() == 7);

		// two PCs in quick succession: the last one wins, no hanging notes
		tx.clear();
		rx.push_back(MetaModule::MidiMessage(uint8_t(0xC0), uint8_t(4)));
		run(m, 3);
		pc(m, 1, 1);
		CHECK(on_note(1) == 0);
		CHECK(int(tx.size()) == 2 * ons());

		// channel filter
		for (int i = 0; i < 16; i++)
			m.menu_changed(0, 1.f);
		CHECK(m.menu_items()[0].value_text == "16");
		tx.clear();
		pc(m, 1, 5);
		CHECK(tx.empty());
		pc(m, 16, 5);
		CHECK(ons() == 7);

		// clock
		tx.clear();
		rx.push_back(MetaModule::MidiMessage(0xF8));
		run(m, 2);
		CHECK(tx.empty());
		m.menu_changed(2, 1.f);
		for (uint8_t s : {0xFA, 0xF8, 0xFC, 0xFE})
			rx.push_back(MetaModule::MidiMessage(s));
		run(m, 2);
		CHECK(tx.size() == 3 && uint8_t(tx[0].status) == 0xFA && uint8_t(tx[2].status) == 0xFC);
		saved = m.save_state();
	}
	{ // Reload in the host's order: load_state, then knobs. Slots must survive.
		M m;
		fresh(m);
		m.load_state(saved);
		m.set_param(Slot, 0.f);
		m.set_param(Kick, 0.3f);
		run(m, 400);
		CHECK(tx.empty());
		CHECK(m.save_state() == saved);
		pc(m, 16, 5);
		CHECK(ons() == 7 && on_note(1) == 23);
		m.menu_changed(4, 1.f); // clear slot 5
		run(m, 5);
		tx.clear();
		press(m, Recall);
		run(m, 100);
		CHECK(tx.empty());
	}
	{ // Trigger and slot CV
		M m;
		fresh(m);
		fill(m, 0, 1);
		fill(m, 31, 7);
		run(m, 500);
		m.set_param(Slot, 0.f);
		tx.clear();
		m.set_input(0, 5.f);
		m.set_input(0, 5.f);
		run(m, 100);
		CHECK(ons() == 7 && on_note(1) == 0);
		m.set_input(0, 0.f);
		m.mark_input_patched(1);
		m.set_input(1, 10.f);
		tx.clear();
		m.set_input(0, 5.f);
		run(m, 100);
		CHECK(on_note(1) == 6);
	}
	{ // Damaged state never crashes and never yields invalid values
		for (std::string s : {std::string(""), std::string("junk"), std::string("SR1 "), std::string("SR1 99 1 0;"),
							  std::string("SR1 0 1 0;99 1 1 1 1 1 1 1 1 0;1 200 1 1 1 1 1 1 1 0;2 1 2;x;3 1 1 1 1 1 1 1 1 99999999;"),
							  saved.substr(0, saved.size() - 3)}) {
			M m;
			fresh(m);
			m.load_state(s);
			run(m, 400);
			for (int p = 1; p <= 4; p++)
				pc(m, 1, p);
			auto t = m.save_state();
			M n;
			n.load_state(t);
			CHECK(n.save_state() == t);
		}
	}
	std::printf(failures ? "%d FAILED\n" : "all tests passed\n", failures);
	return failures != 0;
}
