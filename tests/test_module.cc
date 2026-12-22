// Host test: runs the real module class against a fake MIDI port.
#include "stolper_recall.hh"
#include <cstdio>
#include <deque>

static std::deque<MetaModule::MidiMessage> rx;
namespace MetaModule
{
struct MidiInput::Internal {};
MidiInput::MidiInput() = default;
MidiInput::~MidiInput() = default;
bool MidiInput::pop_message(MidiMessage *m) {
	if (rx.empty())
		return false;
	*m = rx.front();
	rx.pop_front();
	return true;
}
} // namespace MetaModule

static int failures = 0;
#define CHECK(x) \
	do { if (!(x)) { failures++; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

using M = StolperRecallModule;
enum { Slot, Bank, Shuf };

static void run(M &m, int ms) {
	for (int i = 0; i < ms * 48; i++)
		m.update();
}
static void pc(M &m, int ch, int prog) {
	rx.push_back(MetaModule::MidiMessage(uint8_t(0xC0 | (ch - 1)), uint8_t(prog - 1)));
	run(m, 1);
}
static bool out(M &m, float v, int jack = 0) {
	return std::abs(m.get_output(jack) - v) < 0.003f;
}
static std::string screen(M &m) {
	char b[64];
	return {b, m.get_display_text(0, b)};
}

int main() {
	M m;
	m.set_samplerate(48000);
	CHECK(out(m, 0.f));
	CHECK(screen(m) == "Slot 1  PC --\nBank 0.00 V\nShuf 0.00 V");

	// the knob edits the selected slot and is audible at once
	m.set_param(Bank, 0.25f);
	CHECK(out(m, 1.25f));
	m.set_param(Slot, 4 / 15.f);
	CHECK(out(m, 0.f));
	m.set_param(Bank, 0.7f);
	m.set_param(Shuf, 0.4f);
	CHECK(out(m, 3.5f) && out(m, 2.f, 1));

	// program change recalls slots, and the knobs follow
	pc(m, 1, 1);
	CHECK(out(m, 0.f, 1) && m.get_param(Shuf) == 0.f);
	CHECK(out(m, 1.25f) && std::abs(m.get_param(Bank) - 0.25f) < 0.001f && m.get_param(Slot) == 0.f);
	pc(m, 7, 5);
	CHECK(out(m, 3.5f));
	CHECK(screen(m) == "Slot 5  PC 5\nBank 3.50 V\nShuf 2.00 V");
	pc(m, 1, 17); // no such slot: voltage stays, number is shown
	CHECK(out(m, 3.5f) && screen(m) == "Slot 5  PC 17\nBank 3.50 V\nShuf 2.00 V");
	rx.push_back(MetaModule::MidiMessage(0x90, 0, 100)); // other messages do nothing
	run(m, 1);
	CHECK(out(m, 3.5f));

	// channel filter
	for (int i = 0; i < 3; i++)
		m.menu_changed(0, 1.f);
	CHECK(m.menu_items()[0].value_text == "3");
	pc(m, 1, 1);
	CHECK(out(m, 3.5f));
	pc(m, 3, 1);
	CHECK(out(m, 1.25f));
	pc(m, 3, 5);
	const auto saved = m.save_state();

	{ // reload: the host restores knobs in any order after load_state()
		M n;
		n.set_samplerate(48000);
		n.load_state(saved);
		n.set_param(Bank, 0.1f);
		n.set_param(Shuf, 0.9f);
		n.set_param(Slot, 0.f);
		CHECK(n.save_state() == saved && out(n, 3.5f) && out(n, 2.f, 1));
		pc(n, 3, 1); // recall works right away
		CHECK(out(n, 1.25f));
		run(n, 400);
		n.set_param(Bank, 1.f); // and knobs work again
		CHECK(out(n, 5.f));
		n.load_state(""); // reset
		n.set_param(Bank, 0.f);
		CHECK(out(n, 0.f) && n.menu_items()[0].value_text == "Any");
	}

	// damaged or old state gives a clean default
	for (std::string s : {std::string("junk"), std::string("SR2"), std::string("SR3"), std::string("SR3 -1 0 1 2 3"), std::string("SR1 -1 1 0;0 1 1 1 1 1 1 1 1 500;"),
						  saved + " 7", saved + "x", saved.substr(0, saved.rfind(' ') + 1)}) {
		M n;
		n.load_state(s);
		CHECK(out(n, 0.f) && n.save_state() == M{}.save_state());
	}
	{ // patches saved with 0.2.0 keep their bank values
		M n;
		n.load_state("SR2 2 4 250 0 0 0 700 0 0 0 0 0 0 0 0 0 0 0");
		CHECK(out(n, 3.5f) && out(n, 0.f, 1) && n.menu_items()[0].value_text == "3");
	}
	{ // out-of-range numbers are clamped
		M n;
		n.load_state("SR2 99 99 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 999999");
		CHECK(out(n, 5.f));
	}
	std::printf(failures ? "%d FAILED\n" : "all tests passed\n", failures);
	return failures != 0;
}
