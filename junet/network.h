// The JUNET protocol on the teacher's side (number 2). Bytes from the bridge in the core enter through receive(), replies leave through send.
#pragma once
#include "disk.h"
#include "fuji.h"
#include <cstdarg>
#include <functional>
#include <memory>
class Network {
	enum Waiting { NOTHING, FOR_06, FOR_08, FOR_DATA } waiting = NOTHING;
	Bytes r, data, last;
	bool esc = false, inFrame = false, gotZero = false;
	size_t needed = 0, pos = 0;
	uint8_t status = 0;
	int retries = 0, wrDisk = 0, wrTrack = 0, wrSector = 0;
	void log(const char *f, ...) {
		if (!trace) return;
		va_list a;
		va_start(a, f);
		vfprintf(stderr, f, a);
		va_end(a);
		fputc('\n', stderr);
	}
	void release() {
		send({ 0x7D, 3 });
		waiting = NOTHING;
	}
	void sendFrame(const Bytes &b) {
		last = b;
		Bytes o;
		uint8_t s = 0;
		auto d = [&](uint8_t c) {
			o.push_back(c);
			if (c == 0x7D) o.push_back(0x5D);
		};
		d(0);
		for (uint8_t c : b) {
			s = (uint8_t)(s + c);
			d(c);
		}
		d((uint8_t)-s);
		o.push_back(0x7D);
		o.push_back(2);
		send(o);
	}
	void sendChunk() { // the next data frame, or the end frame
		if (pos < data.size()) {
			size_t n = std::min<size_t>(512, data.size() - pos);
			Bytes b = { 0x0F, (uint8_t)n, (uint8_t)(n >> 8) };
			b.insert(b.end(), data.begin() + pos, data.begin() + pos + n);
			pos += n;
			sendFrame(b);
			waiting = FOR_06;
		} else {
			sendFrame({ 8, status, 0 });
			waiting = NOTHING;
		}
	}
	void sendText(uint8_t flag, std::string o) { // reply for SPEC.COM and FUJI.COM: a flag and a text ending with $
		o.resize(std::min<size_t>(o.size(), 900));
		for (auto &c : o)
			if (c == '$') c = 'S';
		o += '$';
		Bytes b = { 0x0F, (uint8_t)((o.size() + 1) & 255), (uint8_t)((o.size() + 1) >> 8), flag };
		b.insert(b.end(), o.begin(), o.end());
		sendFrame(b);
		waiting = NOTHING;
	}
	void reply(Bytes b, uint8_t result = 0) {
		data = std::move(b);
		pos = 0;
		status = result;
		sendFrame({ 0x0D, 0, 0 });
		waiting = FOR_06;
	}
	void command() {
		if (r[0] != 2) {
			log("ramka do %02X, nie do nas", r[0]);
			release();
			return;
		}
		int f = r[5], disk = r[6], track = r[9], sector = r[10];
		char t[80];
		size_t k = 0;
		for (size_t i = 0; i < 23; i++) k += snprintf(t + k, sizeof t - k, "%02X ", r[i]);
		log("polecenie %s", t);
		retries = 0;
		switch (f) {
		case 0x62:
			for (auto &d : disks)
				if (d) d->newSession();
			reply({ 0 });
			break;
		case 0x63: {
			Bytes b(512);
			bool ok = disk < 2 && disks[disk] && disks[disk]->readSector(track, sector, b.data());
			if (!ok && !(disk < 2 && disks[disk])) std::fill(b.begin(), b.end(), 0xE5);
			reply(std::move(b), ok || !(disk < 2 && disks[disk]) ? 0 : 1);
		} break;
		case 0x65: {
			Bytes b = v23 ? ccp23 : ccp;
			b.resize(v23 ? 0x1600 : 0x1700, 0);
			reply(std::move(b));
		} break;
		case 0x64:
			wrDisk = disk;
			wrTrack = track;
			wrSector = sector;
			sendFrame({ 0x0D, 0, 0 });
			waiting = FOR_DATA;
			break; // write: a data frame follows
		case 0x61:
		case 0x67: commit(); [[fallthrough]];
		case 0x60:
		case 0x66: reply({ 0 }); break; // directory lock, unlock, OPEN, CLOSE
		case 0x70: {                    // SPEC program: finds and starts a ZX Spectrum program from tape
			std::string q;
			for (size_t i = 6; i < r.size() && r[i]; i++) q += (char)(r[i] & 127);
			Tape found;
			std::string o = findTape ? findTape(q, found) : "Brak spisu tasm.\r\n";
			sendText(!found.data.empty(), o);
			run(found, false);
		} break;
		case 0x71:   // FUJI line: a command for FujiNet servers
		case 0x72: { // FUJI: is the result ready?
			std::string q, o;
			for (size_t i = 6; i < r.size() && r[i]; i++) q += (char)(r[i] & 127);
			int flag = !fuji ? 0 : f == 0x71 ? fuji->command(q, o) : fuji->poll(o);
			if (!fuji) o = "FujiNet jest wylaczony.\r\n";
			sendText((uint8_t)flag, o);
			if (flag == Fuji::START) run(fuji->take(), false);
		} break;
		case 0x68:
			// CP/J 2.23: [7] = FF is the directory semaphore ([6]: 0 = take, FF = release), otherwise [6,7] = last block, [8] = disk.
			// CP/J 2.24: [6] = disk, file name from [7] (never FF), and the semaphore is functions 60 and 61.
			if (r[7] == 0xFF) {
				v23 = true;
				if (disk == 0xFF) commit();
				reply({ 0, 0 });
				break;
			}
			if (v23) disk = r[8];
			{
				int b = disk < 2 && disks[disk] ? disks[disk]->allocate() : 0;
				reply({ (uint8_t)b, (uint8_t)(b >> 8) });
			}
			break; // block allocation, 0 = none
		default:
			if (f >= 0x40 && f <= 0x4F) {
				v23 = false;
				reply({ 0 });
				break;
			} // CP/M user number
			log("nieznane polecenie %02X", f);
			if (unknown && unknown(r, data))
				reply(data);
			else
				release();
		}
	}
	void frameDone() {
		uint8_t s = 0;
		for (uint8_t c : r) s = (uint8_t)(s + c);
		r.pop_back();
		if (s) {
			log("zla suma, pierwszy bajt %02X", r.empty() ? 0 : r[0]);
			if (++retries < 20 && r[0] != 2)
				sendFrame({ 5, 0, 0xFF });
			else
				release();
			return;
		}
		switch (r[0]) {
		case 6:
			if (waiting == FOR_06)
				sendChunk();
			else
				release();
			break;
		case 5:
			if (!last.empty() && ++retries < 20) {
				log("powtorka");
				auto b = last;
				sendFrame(b);
			} else
				release();
			break;
		case 8: release(); break;
		case 0x0F:
			if (waiting == FOR_DATA) {
				bool ok = r.size() == 515 && wrDisk < 2 && disks[wrDisk] && disks[wrDisk]->writeSector(wrTrack, wrSector, &r[3]);
				sendFrame({ 6, (uint8_t)(ok ? 0 : 0x20), 0 });
				waiting = FOR_08;
			} else
				release();
			break; // 20 = write protected
		default: command();
		}
	}

public:
	// sends a tape or a snapshot to the core; toBasic = switch the computer to BASIC first
	void run(const Tape &t, bool toBasic) {
		if (t.data.empty()) return;
		Bytes w;
		if (toBasic && !t.snapshot) w = { 0x7D, 11 };
		w.push_back(0x7D);
		w.push_back(t.snapshot ? 9 : t.tzx ? 6 : 5);
		for (uint8_t c : t.data) {
			w.push_back(c);
			if (c == 0x7D) w.push_back(0x5D);
		}
		w.push_back(0x7D);
		w.push_back(t.snapshot ? 10 : 7);
		log("wysylam %zu bajtow", t.data.size());
		send(w);
	}
	void commit() {
		for (auto &d : disks)
			if (d) {
				auto o = d->commit();
				if (!o.empty()) fputs(o.c_str(), stderr);
			}
	}
	bool idle() const { return waiting == NOTHING; }
	std::function<void(const Bytes &)> send;
	std::function<bool(const Bytes &, Bytes &)> unknown;
	std::function<std::string(const std::string &, Tape &)> findTape;
	std::unique_ptr<Disk> disks[2];
	std::unique_ptr<Fuji> fuji;
	Bytes ccp, ccp23;
	bool v23 = false, trace = false;
	void receive(uint8_t c) {
		if (!esc && c == 0x7D) {
			esc = true;
			return;
		}
		if (esc) {
			esc = false;
			if (c == 1) {
				inFrame = true;
				gotZero = false;
				r.clear();
				needed = 0;
				return;
			}
			c = 0x7D;
		}
		if (!inFrame) return;
		if (!gotZero) {
			if (c == 0) gotZero = true;
			return;
		}
		r.push_back(c);
		if (r.size() == 1) needed = c == 5 || c == 6 || c == 8 || c == 0x0D ? 4 : c == 0x0F ? 0 : 24;
		if (r[0] == 0x0F && r.size() == 3) needed = 4 + (r[1] | r[2] << 8);
		if (r.size() == 6 && needed == 24 && r[5] >= 0x70 && r[5] <= 0x72) needed = 71; // 64 characters of text
		if (needed && r.size() == needed) {
			inFrame = false;
			frameDone();
		}
	}
};
