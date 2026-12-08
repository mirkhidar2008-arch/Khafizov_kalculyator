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
#include <queue>
#include <functional>
#include "GTS.h"
#include "utils.h"

using namespace std;
using namespace chrono;

template <typename T>
void GTS::AddObject(unordered_map<int, T>& items)
{
	T obj;
	cin >> obj;
	int id = obj.GetId();
	items.emplace(id, std::move(obj));
	cout << "Added. ID = " << id << endl;
}

template <typename T>
void GTS::ShowAll(const unordered_map<int, T>& items)
{
	for (const auto& item : items)
		cout << item.second;
}

template <typename T>
void GTS::ShowFound(const unordered_map<int, T>& items, const vector<int>& ids)
{
	if (ids.empty())
		cout << "Nothing found.\n";
	for (int id : ids)
		cout << items.at(id);
}

template <typename T>
T* GTS::SelectById(unordered_map<int, T>& items)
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
vector<int> GTS::FindByFilter(const unordered_map<int, T>& items, Filter<T, P> f, P param)
{
	vector<int> ids;
	for (const auto& item : items)
		if (f(item.second, param))
			ids.push_back(item.first);
	return ids;
}

bool GTS::CheckPipeByName(const Pipe& p, string param)
{
	return p.name.find(param) != string::npos;
}

bool GTS::CheckPipeByRepair(const Pipe& p, bool param)
{
	return p.underRepair == param;
}

bool GTS::CheckCSByName(const CS& c, string param)
{
	return c.name.find(param) != string::npos;
}

bool GTS::CheckCSByIdle(const CS& c, pair<double, double> range)
{
	double idle = c.GetIdlePercent();
	return idle >= range.first && idle <= range.second;
}

void GTS::EditPipe()
{
	if (Pipe* p = SelectById(pipes))
	{
		p->underRepair = !p->underRepair;
		cout << "Pipe is " << (p->underRepair ? "under repair" : "not under repair") << " now.\n";
	}
}

void GTS::EditCS()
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

void GTS::ConnectStations()
{
	if (stations.size() < 2)
	{
		cout << "Add at least two compressor stations first.\n";
		return;
	}

	int inlet = ReadNumber<int>(cin, "Enter inlet CS ID: ", 1);
	int outlet = ReadNumber<int>(cin, "Enter outlet CS ID: ", 1);
	if (!stations.contains(inlet) || !stations.contains(outlet) || inlet == outlet)
	{
		cout << "Enter two different existing compressor station IDs.\n";
		return;
	}

	int diameter = Pipe::ReadDiameter(cin);
	auto pipe = find_if(pipes.begin(), pipes.end(), [diameter](const auto& entry)
	{
		return entry.second.diameter == diameter && !entry.second.IsConnected();
	});

	if (pipe == pipes.end())
	{
		cout << "No free pipe with this diameter. Creating a pipe.\n";
		Pipe newPipe;
		newPipe.ReadFromConsole(cin, diameter);
		int id = newPipe.GetId();
		pipe = pipes.emplace(id, std::move(newPipe)).first;
	}

	pipe->second.inletStationId = inlet;
	pipe->second.outletStationId = outlet;
	cout << "Connected CS #" << inlet << " -> CS #" << outlet
		<< " using pipe #" << pipe->first << ".\n";
}

void GTS::PrintTopologicalOrder() const
{
	unordered_map<int, vector<const Pipe*>> outgoing;
	unordered_map<int, size_t> indegree;
	size_t connectedPipeCount = 0;
	for (const auto& [id, pipe] : pipes)
	{
		if (!pipe.IsConnected())
			continue;
		outgoing[pipe.inletStationId].push_back(&pipe);
		indegree.try_emplace(pipe.inletStationId, 0);
		++indegree[pipe.outletStationId];
		++connectedPipeCount;
	}

	if (connectedPipeCount == 0)
	{
		cout << "No connected pipes.\n";
		return;
	}

	// Kahn's algorithm processes stations and outputs the IDs of their outgoing pipes.
	priority_queue<int, vector<int>, greater<int>> ready;
	for (const auto& [id, degree] : indegree)
		if (degree == 0)
			ready.push(id);

	vector<int> order;
	order.reserve(connectedPipeCount);
	while (!ready.empty())
	{
		int id = ready.top();
		ready.pop();
		auto edges = outgoing.find(id);
		if (edges == outgoing.end())
			continue;

		auto& outgoingPipes = edges->second;
		sort(outgoingPipes.begin(), outgoingPipes.end(), [](const Pipe* lhs, const Pipe* rhs)
		{
			return lhs->GetId() < rhs->GetId();
		});
		for (const Pipe* pipe : outgoingPipes)
		{
			order.push_back(pipe->GetId());
			if (--indegree.at(pipe->outletStationId) == 0)
				ready.push(pipe->outletStationId);
		}
	}

	if (order.size() != connectedPipeCount)
	{
		cout << "Topological sorting is impossible: the network contains a directed cycle.\n";
		return;
	}

	cout << "Topological order (pipe IDs):\n";
	for (size_t i = 0; i < order.size(); ++i)
		cout << (i == 0 ? "" : " ") << order[i];
	cout << '\n';
}

bool GTS::DeletePipe(int id)
{
	auto pipe = pipes.find(id);
	if (pipe == pipes.end())
	{
		cout << "Object with this ID was not found.\n";
		return false;
	}
	if (pipe->second.HasGasFlow()
		&& ReadNumber<int>(cin, "Gas is flowing through pipe #" + to_string(id)
			+ ". Disconnect and delete it? (1 - yes, 0 - cancel): ", 0, 1) == 0)
		return false;
	pipe->second.Disconnect();
	pipes.erase(pipe);
	return true;
}

void GTS::DeleteObject()
{
	bool isPipe = ReadNumber<int>(cin, "1 - delete pipe, 2 - delete CS: ", 1, 2) == 1;
	int id = ReadNumber<int>(cin, "Enter object ID: ", 1);
	if (isPipe)
	{
		cout << (DeletePipe(id) ? "Deleted.\n" : "No pipe deleted.\n");
		return;
	}
	if (stations.erase(id) == 0)
	{
		cout << "Object with this ID was not found.\n";
		return;
	}
	for (auto& [pipeId, pipe] : pipes)
		if (pipe.inletStationId == id || pipe.outletStationId == id)
			pipe.Disconnect();
	cout << "Deleted. Pipes connected to this station are now free.\n";
}

vector<int> GTS::SearchPipes()
{
	if (ReadNumber<int>(cin, "Search by 1 - name, 2 - repair status: ", 1, 2) == 1)
		return FindByFilter(pipes, CheckPipeByName, ReadLine(cin, "Name contains: "));
	bool repair = ReadNumber<int>(cin, "1 - under repair, 2 - not under repair: ", 1, 2) == 1;
	return FindByFilter(pipes, CheckPipeByRepair, repair);
}

vector<int> GTS::SearchStations()
{
	if (ReadNumber<int>(cin, "Search by 1 - name, 2 - percent of idle shops: ", 1, 2) == 1)
		return FindByFilter(stations, CheckCSByName, ReadLine(cin, "Name contains: "));
	double lo = ReadNumber<double>(cin, "Min percent: ", 0, 100);
	double hi = ReadNumber<double>(cin, "Max percent: ", lo, 100);
	return FindByFilter(stations, CheckCSByIdle, make_pair(lo, hi));
}

set<int> GTS::ChooseIds(const vector<int>& found)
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

void GTS::BatchEditPipes()
{
	vector<int> found = SearchPipes();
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
	size_t processed = 0;
	for (int id : ids)
	{
		if (action == 3)
			processed += DeletePipe(id);
		else
		{
			pipes.at(id).underRepair = (action == 1);
			++processed;
		}
	}
	cout << "Pipes processed: " << processed << "\n";
}

template <typename T>
void GTS::SaveMap(ostream& out, const unordered_map<int, T>& items)
{
	out << items.size() << '\n';
	for (const auto& item : items)
		item.second.Save(out);
}

template <typename T>
bool GTS::LoadMap(istream& in, unordered_map<int, T>& items)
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
int GTS::NextFreeId(const unordered_map<int, T>& items)
{
	int maxId = 0;
	for (const auto& item : items)
		maxId = max(maxId, item.first);
	return maxId + 1;
}

void GTS::SaveConnections(ostream& out) const
{
	out << "CONNECTIONS\n";
	for (const auto& [id, pipe] : pipes)
		if (pipe.IsConnected())
			out << id << ' ' << pipe.inletStationId << ' ' << pipe.outletStationId << '\n';
}

bool GTS::LoadConnections(istream& in, unordered_map<int, Pipe>& pipes, const unordered_map<int, CS>& stations)
{
	in >> ws;
	if (in.eof())
		return !in.bad(); // Lab 2 save files end after the station list.

	string tag;
	if (!(in >> tag) || tag != "CONNECTIONS")
		return false;

	while (true)
	{
		in >> ws;
		if (in.eof())
			return !in.bad();

		int pipeId, inlet, outlet;
		if (!(in >> pipeId >> inlet >> outlet))
			return false;
		auto pipe = pipes.find(pipeId);
		if (pipe == pipes.end() || pipe->second.IsConnected()
			|| !Pipe::IsNetworkDiameter(pipe->second.diameter)
			|| inlet == outlet || !stations.contains(inlet) || !stations.contains(outlet))
			return false;
		pipe->second.inletStationId = inlet;
		pipe->second.outletStationId = outlet;
	}
}

void GTS::SaveData() const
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
	SaveConnections(fout);
	cout << (fout ? "Data saved.\n" : "Error while writing the file.\n");
}

void GTS::LoadData()
{
	string fileName = ReadLine(cin, "File name to load: ");
	ifstream fin(fileName);
	unordered_map<int, Pipe> newPipes;
	unordered_map<int, CS> newStations;
	int nextPipeId = Pipe::GetNextId();
	int nextStationId = CS::GetNextId();
	if (!fin || !LoadMap(fin, newPipes) || !LoadMap(fin, newStations)
		|| !LoadConnections(fin, newPipes, newStations))
	{
		Pipe::SetNextId(nextPipeId);
		CS::SetNextId(nextStationId);
		cout << "Failed to load data (file not found or corrupted). Current data unchanged.\n";
		return;
	}
	pipes = std::move(newPipes);
	stations = std::move(newStations);
	Pipe::SetNextId(NextFreeId(pipes));
	CS::SetNextId(NextFreeId(stations));
	cout << "Data loaded.\n";
}

void GTS::PrintMenu()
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
12. Connect compressor stations
13. Topological sort
0. Exit
)";
}

string GTS::MakeLogName()
{
	return "log_" + format("{:%Y-%m-%d_%H-%M-%S}", floor<seconds>(system_clock::now())) + ".txt";
}

int GTS::Run()
{
	ofstream logfile(MakeLogName());
	redirect_output_wrapper cerr_out(cerr);
	if (logfile)
		cerr_out.redirect(logfile);
	else
		cout << "Warning: log file was not created.\n";
	try
	{
		while (true)
		{
			PrintMenu();
			switch (ReadNumber<int>(cin, "Choose menu item: ", 0, 13))
			{
			case 1: AddObject(pipes); break;
			case 2: AddObject(stations); break;
			case 3: ShowAll(pipes); ShowAll(stations); break;
			case 4: EditPipe(); break;
			case 5: EditCS(); break;
			case 6: DeleteObject(); break;
			case 7: ShowFound(pipes, SearchPipes()); break;
			case 8: ShowFound(stations, SearchStations()); break;
			case 9: BatchEditPipes(); break;
			case 10: SaveData(); break;
			case 11: LoadData(); break;
			case 12: ConnectStations(); break;
			case 13: PrintTopologicalOrder(); break;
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
