#include "Pipe.h"
#include "utils.h"
using namespace std;

int Pipe::nextId = 1;

bool Pipe::IsNetworkDiameter(int value)
{
	return value == 500 || value == 700 || value == 1000 || value == 1400;
}

int Pipe::ReadDiameter(istream& in)
{
	while (true)
	{
		int value = ReadNumber<int>(in, "Pipe diameter, mm (500, 700, 1000, 1400): ");
		if (IsNetworkDiameter(value))
			return value;
		cout << "Choose one of the four supported diameters.\n";
	}
}

void Pipe::ReadFromConsole(istream& in, int selectedDiameter)
{
	name = ReadLine(in, "Kilometer mark (name): ");
	length = ReadNumber<double>(in, "Pipe length, km: ", 0.001);
	diameter = selectedDiameter == 0 ? ReadDiameter(in) : selectedDiameter;
}

void Pipe::Save(ostream& out) const
{
	out << id << '\n' << name << '\n'
		<< length << ' ' << diameter << ' ' << underRepair << '\n';
}

bool Pipe::Load(istream& in)
{
	in >> id;
	getline(in >> ws, name);
	in >> length >> diameter >> underRepair;
	return in && id > 0 && !name.empty() && length > 0 && diameter > 0;
}

ostream& operator << (ostream& out, const Pipe& p)
{
	out << "\n--- PIPE ---\nID: " << p.id
		<< "\nName: " << p.name
		<< "\nLength: " << p.length << " km"
		<< "\nDiameter: " << p.diameter << " mm"
		<< "\nUnder repair: " << (p.underRepair ? "yes" : "no") << '\n';
	if (p.IsConnected())
		return out << "Connection: CS #" << p.inletStationId << " -> CS #" << p.outletStationId << '\n';
	return out << "Connection: free\n";
}

istream& operator >> (istream& in, Pipe& p)
{
	p.ReadFromConsole(in);
	return in;
}
