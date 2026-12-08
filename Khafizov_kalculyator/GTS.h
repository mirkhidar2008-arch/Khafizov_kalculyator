#pragma once

#include "CS.h"
#include "Pipe.h"

#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

class GTS
{
public:
	int Run();

private:
	std::unordered_map<int, Pipe> pipes;
	std::unordered_map<int, CS> stations;

	void ConnectStations();
	void PrintTopologicalOrder() const;
	void EditPipe();
	void EditCS();
	bool DeletePipe(int id);
	void DeleteObject();
	void BatchEditPipes();
	std::vector<int> SearchPipes();
	std::vector<int> SearchStations();
	void SaveData() const;
	void LoadData();
	void SaveConnections(std::ostream& out) const;
	static bool LoadConnections(std::istream& in, std::unordered_map<int, Pipe>& pipes,
		const std::unordered_map<int, CS>& stations);
	static std::set<int> ChooseIds(const std::vector<int>& found);
	static void PrintMenu();
	static std::string MakeLogName();

	template <typename T, typename P>
	using Filter = bool(*)(const T& item, P param);

	template <typename T>
	static void AddObject(std::unordered_map<int, T>& items);
	template <typename T>
	static void ShowAll(const std::unordered_map<int, T>& items);
	template <typename T>
	static void ShowFound(const std::unordered_map<int, T>& items, const std::vector<int>& ids);
	template <typename T>
	static T* SelectById(std::unordered_map<int, T>& items);
	template <typename T, typename P>
	static std::vector<int> FindByFilter(const std::unordered_map<int, T>& items, Filter<T, P> f, P param);
	template <typename T>
	static void SaveMap(std::ostream& out, const std::unordered_map<int, T>& items);
	template <typename T>
	static bool LoadMap(std::istream& in, std::unordered_map<int, T>& items);
	template <typename T>
	static int NextFreeId(const std::unordered_map<int, T>& items);

	static bool CheckPipeByName(const Pipe& pipe, std::string pattern);
	static bool CheckPipeByRepair(const Pipe& pipe, bool underRepair);
	static bool CheckCSByName(const CS& station, std::string pattern);
	static bool CheckCSByIdle(const CS& station, std::pair<double, double> range);
};
