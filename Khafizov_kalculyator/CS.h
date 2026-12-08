#pragma once
#include <iostream>
#include <string>

class CS
{
	static int nextId;
	int id;
public:
	std::string name;
	int shopsTotal = 0;
	int shopsWorking = 0;
	int stationClass = 0;

	CS() : id(nextId++) {}
	int GetId() const { return id; }
	static int GetNextId() { return nextId; }
	static void SetNextId(int value) { nextId = value; }
	double GetIdlePercent() const
	{
		return shopsTotal ? (shopsTotal - shopsWorking) * 100.0 / shopsTotal : 0;
	}

	void Save(std::ostream& out) const;
	bool Load(std::istream& in);

	friend std::ostream& operator << (std::ostream& out, const CS& c);
	friend std::istream& operator >> (std::istream& in, CS& c);
};
