#pragma once
#include <iostream>
#include <string>

class Pipe
{
	static int nextId;
	int id;
public:
	std::string name;
	double length = 0;
	int diameter = 0;
	bool underRepair = false;
	int inletStationId = 0;
	int outletStationId = 0;

	Pipe() : id(nextId++) {}
	int GetId() const { return id; }
	static int GetNextId() { return nextId; }
	static void SetNextId(int value) { nextId = value; }
	bool IsConnected() const { return inletStationId != 0; }
	bool HasGasFlow() const { return IsConnected() && !underRepair; }
	void Disconnect()
	{
		inletStationId = 0;
		outletStationId = 0;
	}

	static bool IsNetworkDiameter(int value);
	static int ReadDiameter(std::istream& in);
	void ReadFromConsole(std::istream& in, int selectedDiameter = 0);
	void Save(std::ostream& out) const;
	bool Load(std::istream& in);

	friend std::ostream& operator << (std::ostream& out, const Pipe& p);
	friend std::istream& operator >> (std::istream& in, Pipe& p);
};
