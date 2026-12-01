#include "Pipe.h"
#include "utils.h"
using namespace std;

int Pipe::nextId = 1;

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
	return out << "\n--- PIPE ---\nID: " << p.id
		<< "\nName: " << p.name
		<< "\nLength: " << p.length << " km"
		<< "\nDiameter: " << p.diameter << " mm"
		<< "\nUnder repair: " << (p.underRepair ? "yes" : "no") << '\n';
}

istream& operator >> (istream& in, Pipe& p)
{
	p.name = ReadLine(in, "Kilometer mark (name): ");
	p.length = ReadNumber<double>(in, "Pipe length, km: ", 0.001);
	p.diameter = ReadNumber<int>(in, "Pipe diameter, mm: ", 1);
	return in;
}
