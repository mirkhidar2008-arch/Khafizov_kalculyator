#include "CS.h"
#include "utils.h"
using namespace std;

int CS::nextId = 1;

void CS::Save(ostream& out) const
{
	out << id << '\n' << name << '\n'
		<< shopsTotal << ' ' << shopsWorking << ' ' << stationClass << '\n';
}

bool CS::Load(istream& in)
{
	in >> id;
	getline(in >> ws, name);
	in >> shopsTotal >> shopsWorking >> stationClass;
	return in && id > 0 && !name.empty() && shopsTotal > 0
		&& shopsWorking >= 0 && shopsWorking <= shopsTotal && stationClass > 0;
}

ostream& operator << (ostream& out, const CS& c)
{
	return out << "\n--- COMPRESSOR STATION ---\nID: " << c.id
		<< "\nName: " << c.name
		<< "\nTotal shops: " << c.shopsTotal
		<< "\nWorking shops: " << c.shopsWorking
		<< "\nIdle shops: " << c.GetIdlePercent() << " %"
		<< "\nStation class: " << c.stationClass << '\n';
}

istream& operator >> (istream& in, CS& c)
{
	c.name = ReadLine(in, "Station name: ");
	c.shopsTotal = ReadNumber<int>(in, "Number of shops: ", 1);
	c.shopsWorking = ReadNumber<int>(in, "Number of working shops: ", 0, c.shopsTotal);
	c.stationClass = ReadNumber<int>(in, "Station class: ", 1);
	return in;
}
