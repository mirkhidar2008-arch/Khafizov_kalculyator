#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <set>
#include <vector>
#include <string>
#include <algorithm>
#include <utility>
#include <limits>
#include <iomanip>
#include <chrono>
#include <format>
#include "Pipe.h"
#include "CS.h"
#include "utils.h"

using namespace std;
using namespace chrono;

template <typename T, typename P>
using Filter = bool(*)(const T& item, P param);

template <typename T>
void AddObject(unordered_map<int, T>& items)
{
	T obj;
	cin >> obj;
	int id = obj.GetId();
	items.emplace(id, std::move(obj));
	cout << "Added. ID = " << id << endl;
}

template <typename T>
void ShowAll(const unordered_map<int, T>& items)
{
	for (const auto& item : items)
		cout << item.second;
}

template <typename T>
void ShowFound(const unordered_map<int, T>& items, const vector<int>& ids)
{
	if (ids.empty())
		cout << "Nothing found.\n";
	for (int id : ids)
		cout << items.at(id);
}

template <typename T>
T* SelectById(unordered_map<int, T>& items)
{
	int id = ReadNumber<int>(cin, "Enter object ID: ", 1);
	auto it = items.find(id);
	if (it == items.end())
	{
		cout << "Object with this ID was not found.\n";
		return nullptr;
	}
	return &it->second;
}

template <typename T, typename P>
vector<int> FindByFilter(const unordered_map<int, T>& items, Filter<T, P> f, P param)
{
	vector<int> ids;
	for (const auto& item : items)
		if (f(item.second, param))
			ids.push_back(item.first);
	return ids;
}

bool CheckPipeByName(const Pipe& p, string param)
{
	return p.name.find(param) != string::npos;
}

bool CheckPipeByRepair(const Pipe& p, bool param)
{
	return p.underRepair == param;
}

bool CheckCSByName(const CS& c, string param)
{
	return c.name.find(param) != string::npos;
}

bool CheckCSByIdle(const CS& c, pair<double, double> range)
{
	double idle = c.GetIdlePercent();
	return idle >= range.first && idle <= range.second;
}

void EditPipe(unordered_map<int, Pipe>& pipes)
{
	if (Pipe* p = SelectById(pipes))
	{
		p->underRepair = !p->underRepair;
		cout << "Pipe is " << (p->underRepair ? "under repair" : "not under repair") << " now.\n";
	}
}

void EditCS(unordered_map<int, CS>& stations)
{
	CS* c = SelectById(stations);
	if (!c)
		return;
	int delta = ReadNumber<int>(cin, "1 - start shop, 2 - stop shop: ", 1, 2) == 1 ? 1 : -1;
	int newValue = c->shopsWorking + delta;
	if (newValue < 0 || newValue > c->shopsTotal)
	{
		cout << "Impossible.\n";
		return;
	}
	c->shopsWorking = newValue;
	cout << "Working shops: " << c->shopsWorking << " of " << c->shopsTotal << "\n";
}

void DeleteObject(unordered_map<int, Pipe>& pipes, unordered_map<int, CS>& stations)
{
	bool isPipe = ReadNumber<int>(cin, "1 - delete pipe, 2 - delete CS: ", 1, 2) == 1;
	int id = ReadNumber<int>(cin, "Enter object ID: ", 1);
	size_t removed = isPipe ? pipes.erase(id) : stations.erase(id);
	cout << (removed ? "Deleted.\n" : "Object with this ID was not found.\n");
}

vector<int> SearchPipes(const unordered_map<int, Pipe>& pipes)
{
	if (ReadNumber<int>(cin, "Search by 1 - name, 2 - repair status: ", 1, 2) == 1)
		return FindByFilter(pipes, CheckPipeByName, ReadLine(cin, "Name contains: "));
	bool repair = ReadNumber<int>(cin, "1 - under repair, 2 - not under repair: ", 1, 2) == 1;
	return FindByFilter(pipes, CheckPipeByRepair, repair);
}

vector<int> SearchStations(const unordered_map<int, CS>& stations)
{
	if (ReadNumber<int>(cin, "Search by 1 - name, 2 - percent of idle shops: ", 1, 2) == 1)
		return FindByFilter(stations, CheckCSByName, ReadLine(cin, "Name contains: "));
	double lo = ReadNumber<double>(cin, "Min percent: ", 0, 100);
	double hi = ReadNumber<double>(cin, "Max percent: ", lo, 100);
	return FindByFilter(stations, CheckCSByIdle, make_pair(lo, hi));
}

set<int> ChooseIds(const vector<int>& found)
{
	if (ReadNumber<int>(cin, "1 - all found, 2 - choose by ID: ", 1, 2) == 1)
		return set<int>(found.begin(), found.end());
	set<int> chosen;
	istringstream ss(ReadLine(cin, "IDs separated by spaces: "));
	int id;
	while (ss >> id)
	{
		if (find(found.begin(), found.end(), id) != found.end())
			chosen.insert(id);
		else
			cout << "ID " << id << " is not among the found objects, skipped.\n";
	}
	if (!ss.eof())
		cout << "Input was stopped at an invalid value.\n";
	return chosen;
}

void BatchEditPipes(unordered_map<int, Pipe>& pipes)
{
	vector<int> found = SearchPipes(pipes);
	ShowFound(pipes, found);
	if (found.empty())
		return;
	set<int> ids = ChooseIds(found);
	if (ids.empty())
	{
		cout << "Nothing selected.\n";
		return;
	}
	int action = ReadNumber<int>(cin,
		"1 - set \"under repair\", 2 - set \"not under repair\", 3 - delete: ", 1, 3);
	for (int id : ids)
	{
		if (action == 3)
			pipes.erase(id);
		else
			pipes.at(id).underRepair = (action == 1);
	}
	cout << "Pipes processed: " << ids.size() << "\n";
}

template <typename T>
void SaveMap(ostream& out, const unordered_map<int, T>& items)
{
	out << items.size() << '\n';
	for (const auto& item : items)
		item.second.Save(out);
}

template <typename T>
bool LoadMap(istream& in, unordered_map<int, T>& items)
{
	size_t count;
	if (!(in >> count))
		return false;
	while (count--)
	{
		T item;
		if (!item.Load(in) || !items.emplace(item.GetId(), item).second)
			return false;
	}
	return true;
}

template <typename T>
int NextFreeId(const unordered_map<int, T>& items)
{
	int maxId = 0;
	for (const auto& item : items)
		maxId = max(maxId, item.first);
	return maxId + 1;
}

void SaveData(const unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations)
{
	string fileName = ReadLine(cin, "File name to save: ");
	ofstream fout(fileName);
	if (!fout)
	{
		cout << "Failed to open file for writing.\n";
		return;
	}
	fout << setprecision(numeric_limits<double>::digits10);
	SaveMap(fout, pipes);
	SaveMap(fout, stations);
	cout << (fout ? "Data saved.\n" : "Error while writing the file.\n");
}

void LoadData(unordered_map<int, Pipe>& pipes, unordered_map<int, CS>& stations)
{
	string fileName = ReadLine(cin, "File name to load: ");
	ifstream fin(fileName);
	unordered_map<int, Pipe> newPipes;
	unordered_map<int, CS> newStations;
	if (!fin || !LoadMap(fin, newPipes) || !LoadMap(fin, newStations))
	{
		cout << "Failed to load data (file not found or corrupted). Current data unchanged.\n";
		return;
	}
	pipes = std::move(newPipes);
	stations = std::move(newStations);
	Pipe::SetNextId(NextFreeId(pipes));
	CS::SetNextId(NextFreeId(stations));
	cout << "Data loaded.\n";
}

void PrintMenu()
{
	cout << R"(
        PIPELINE TRANSPORT
1. Add pipe
2. Add compressor station
3. Show all objects
4. Edit pipe (repair status)
5. Edit compressor station
6. Delete object
7. Search pipes
8. Search compressor stations
9. Batch edit pipes
10. Save to file
11. Load from file
0. Exit
)";
}

string MakeLogName()
{
	return "log_" + format("{:%Y-%m-%d_%H-%M-%S}", floor<seconds>(system_clock::now())) + ".txt";
}

int main()
{
	redirect_output_wrapper cerr_out(cerr);
	ofstream logfile(MakeLogName());
	if (logfile)
		cerr_out.redirect(logfile);
	else
		cout << "Warning: log file was not created.\n";
	unordered_map<int, Pipe> pipes;
	unordered_map<int, CS> stations;
	try
	{
		while (true)
		{
			PrintMenu();
			switch (ReadNumber<int>(cin, "Choose menu item: ", 0, 11))
			{
			case 1: AddObject(pipes); break;
			case 2: AddObject(stations); break;
			case 3: ShowAll(pipes); ShowAll(stations); break;
			case 4: EditPipe(pipes); break;
			case 5: EditCS(stations); break;
			case 6: DeleteObject(pipes, stations); break;
			case 7: ShowFound(pipes, SearchPipes(pipes)); break;
			case 8: ShowFound(stations, SearchStations(stations)); break;
			case 9: BatchEditPipes(pipes); break;
			case 10: SaveData(pipes, stations); break;
			case 11: LoadData(pipes, stations); break;
			case 0: return 0;
			}
		}
	}
	catch (const exception& e)
	{
		cerr << e.what() << endl;
		cout << "\n" << e.what() << ". Exiting.\n";
		return 1;
	}
}
