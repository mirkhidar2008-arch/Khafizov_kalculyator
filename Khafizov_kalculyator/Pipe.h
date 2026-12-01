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

	Pipe() : id(nextId++) {}
	int GetId() const { return id; }
	static void SetNextId(int value) { nextId = value; }

	void Save(std::ostream& out) const;
	bool Load(std::istream& in);

	friend std::ostream& operator << (std::ostream& out, const Pipe& p);
	friend std::istream& operator >> (std::istream& in, Pipe& p);
};
