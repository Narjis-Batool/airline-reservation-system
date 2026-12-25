#include <iostream>
#include <iomanip>
#include <cstring>
#include <cstdlib>
#include <climits>

using namespace std;

#define MAXCITY 30
#define MAXFLIGHT 200
#define ROUNDTRIP 0
#define ONEWAY 1
#define MINLAYOVER 30
#define INF 1000000000

struct FlightType
{
    int FlightNo;
    char *startCity;
    int timeDepart;
    char *endCity;
    int timeArrival;
    int noOfPassengers;
    FlightType *nextDeparture;
    FlightType *nextArrival;
};

struct CityListType
{
    char *cityName;
    FlightType *nextDeparture;
    FlightType *nextArrival;
};

struct FlightNumberListType
{
    int FlightNo;
    FlightType *flight;
};

struct RouteType
{
    int Day;
    int nHops;
    int FlightNo1;
    int FlightNo2;
};

struct ReservationType
{
    char *firstName;
    char *lastName;
    int tripType;
    RouteType route1;
    RouteType route2;
    ReservationType *nextReserve;
};

CityListType cityList[MAXCITY];
FlightNumberListType flightList[MAXFLIGHT];
int flightCount = 0;

ReservationType *reserveHead = NULL;
ReservationType *reserveTail = NULL;

int Hash(const char *cityName)
{
    unsigned long h = 5381;
    int c;
    while ((c = *cityName++))
    {
        h = ((h << 5) + h) + c;
    }
    return (int)(h % MAXCITY);
}

int toMinutes(int hhmm)
{
    int h = hhmm / 100;
    int m = hhmm % 100;
    return h * 60 + m;
}

int getDurationMinutes(int timeDepart, int timeArrival)
{
    int d = toMinutes(timeDepart);
    int a = toMinutes(timeArrival);
    if (a < d)
        a += 1440;
    return a - d;
}

int getLayoverMinutes(int arrTime1, int depTime2)
{
    int a1 = toMinutes(arrTime1);
    int d2 = toMinutes(depTime2);
    if (d2 < a1)
        d2 += 1440;
    return d2 - a1;
}

void initCityList()
{
    for (int i = 0; i < MAXCITY; ++i)
    {
        cityList[i].cityName = NULL;
        cityList[i].nextDeparture = NULL;
        cityList[i].nextArrival = NULL;
    }
}

int findOrInsertCity(const char *cityName)
{
    int iSave = Hash(cityName);
    int i = iSave;

    while (cityList[i].cityName != NULL)
    {
        if (strcmp(cityName, cityList[i].cityName) == 0)
        {
            return i;
        }
        i = (i + 1) % MAXCITY;
        if (i == iSave)
            return -1;
    }

    cityList[i].cityName = new char[strlen(cityName) + 1];
    strcpy(cityList[i].cityName, cityName);
    cityList[i].nextDeparture = NULL;
    cityList[i].nextArrival = NULL;
    return i;
}

int findCityIndex(const char *cityName)
{
    int iSave = Hash(cityName);
    int i = iSave;
    while (cityList[i].cityName != NULL)
    {
        if (strcmp(cityName, cityList[i].cityName) == 0)
        {
            return i;
        }
        i = (i + 1) % MAXCITY;
        if (i == iSave)
            return -1;
    }
    return -1;
}

int compareNames(const char *last1, const char *first1,
                 const char *last2, const char *first2)
{
    int cmp = strcmp(last1, last2);
    if (cmp != 0)
        return cmp;
    return strcmp(first1, first2);
}

void insertIntoFlightList(FlightType *flight)
{
    if (flightCount >= MAXFLIGHT)
    {
        cout << "Flight list is full!\n";
        return;
    }
    int pos = flightCount;

    while (pos > 0 && flightList[pos - 1].FlightNo > flight->FlightNo)
    {
        flightList[pos] = flightList[pos - 1];
        --pos;
    }
    flightList[pos].FlightNo = flight->FlightNo;
    flightList[pos].flight = flight;
    ++flightCount;
}

void insertDepartureSorted(int cityIdx, FlightType *flight)
{
    FlightType *head = cityList[cityIdx].nextDeparture;

    if (head == NULL || flight->timeDepart < head->timeDepart)
    {
        flight->nextDeparture = head;
        cityList[cityIdx].nextDeparture = flight;
        return;
    }

    FlightType *curr = head;
    while (curr->nextDeparture != NULL && curr->nextDeparture->timeDepart <= flight->timeDepart)
    {
        curr = curr->nextDeparture;
    }
    flight->nextDeparture = curr->nextDeparture;
    curr->nextDeparture = flight;
}

void insertArrivalSorted(int cityIdx, FlightType *flight)
{
    FlightType *head = cityList[cityIdx].nextArrival;

    if (head == NULL || flight->timeArrival < head->timeArrival)
    {
        flight->nextArrival = head;
        cityList[cityIdx].nextArrival = flight;
        return;
    }

    FlightType *curr = head;
    while (curr->nextArrival != NULL && curr->nextArrival->timeArrival <= flight->timeArrival)
    {
        curr = curr->nextArrival;
    }
    flight->nextArrival = curr->nextArrival;
    curr->nextArrival = flight;
}

FlightType *MakeFlightNode(int FlightNo, const char *startCity, int timeDepart,
                           const char *endCity, int timeArrival)
{
    FlightType *node = new FlightType;

    node->FlightNo = FlightNo;
    node->startCity = new char[strlen(startCity) + 1];
    strcpy(node->startCity, startCity);
    node->timeDepart = timeDepart;
    node->endCity = new char[strlen(endCity) + 1];
    strcpy(node->endCity, endCity);
    node->timeArrival = timeArrival;
    node->noOfPassengers = 0;
    node->nextDeparture = NULL;
    node->nextArrival = NULL;

    int startIdx = findOrInsertCity(startCity);
    int endIdx = findOrInsertCity(endCity);
    if (startIdx != -1)
        insertDepartureSorted(startIdx, node);
    if (endIdx != -1)
        insertArrivalSorted(endIdx, node);
    insertIntoFlightList(node);

    return node;
}

void ReadFlightData()
{
    initCityList();
    flightCount = 0;

    MakeFlightNode(111, "Lahore", 700, "Karachi", 830);
    MakeFlightNode(222, "Lahore", 800, "Peshawar", 845);
    MakeFlightNode(333, "Lahore", 900, "Quetta", 1045);
    MakeFlightNode(401, "Karachi", 930, "Islamabad", 1130);
    MakeFlightNode(402, "Karachi", 1100, "Quetta", 1220);
    MakeFlightNode(501, "Islamabad", 730, "Lahore", 825);
    MakeFlightNode(502, "Islamabad", 1230, "Peshawar", 1315);
    MakeFlightNode(601, "Peshawar", 930, "Karachi", 1145);
    MakeFlightNode(602, "Peshawar", 1400, "Islamabad", 1445);
    MakeFlightNode(701, "Quetta", 1300, "Lahore", 1440);
    MakeFlightNode(702, "Quetta", 1530, "Karachi", 1650);
    MakeFlightNode(801, "Islamabad", 1500, "Multan", 1610);
    MakeFlightNode(802, "Multan", 1700, "Karachi", 1830);
}

void DisplayFlightInfo(FlightType *flight)
{
    if (!flight)
        return;
    cout << left << setw(10) << flight->FlightNo
         << setw(14) << flight->startCity
         << setw(10) << flight->timeDepart
         << setw(14) << flight->endCity
         << setw(10) << flight->timeArrival
         << flight->noOfPassengers << "\n";
}

void printHeader()
{
    cout << left << setw(10) << "FlightNo"
         << setw(14) << "StartCity"
         << setw(10) << "Depart"
         << setw(14) << "EndCity"
         << setw(10) << "Arrival"
         << "Passengers\n";
    cout << string(68, '-') << "\n";
}

void DisplayAllFlightsData()
{
    cout << "\n";
    printHeader();
    for (int i = 0; i < flightCount; ++i)
    {
        DisplayFlightInfo(flightList[i].flight);
    }
}

FlightType *FlightByNumber(int FlightNo)
{
    int leftIdx = 0, rightIdx = flightCount - 1;
    while (leftIdx <= rightIdx)
    {
        int mid = leftIdx + (rightIdx - leftIdx) / 2;
        if (flightList[mid].FlightNo == FlightNo)
        {
            return flightList[mid].flight;
        }
        else if (flightList[mid].FlightNo < FlightNo)
        {
            leftIdx = mid + 1;
        }
        else
        {
            rightIdx = mid - 1;
        }
    }
    return NULL;
}

void DisplayAllCities()
{
    cout << "\n"
         << left << setw(10) << "HashIdx" << "City Name\n";
    cout << string(30, '-') << "\n";
    for (int i = 0; i < MAXCITY; ++i)
    {
        if (cityList[i].cityName != NULL)
        {
            cout << left << setw(10) << i << cityList[i].cityName << "\n";
        }
    }
}

FlightType *CityDepartureList(const char *cityName)
{
    int idx = findCityIndex(cityName);
    if (idx == -1)
        return NULL;
    return cityList[idx].nextDeparture;
}

FlightType *CityArrivalList(const char *cityName)
{
    int idx = findCityIndex(cityName);
    if (idx == -1)
        return NULL;
    return cityList[idx].nextArrival;
}

void DisplayDepartureList(const char *cityName)
{
    FlightType *dep = CityDepartureList(cityName);
    if (!dep)
    {
        cout << "No departures found for " << cityName << ".\n";
        return;
    }
    cout << "\nDepartures from " << cityName << ":\n";
    printHeader();
    while (dep != NULL)
    {
        DisplayFlightInfo(dep);
        dep = dep->nextDeparture;
    }
}

void DisplayArrivalList(const char *cityName)
{
    FlightType *arr = CityArrivalList(cityName);
    if (!arr)
    {
        cout << "No arrivals found for " << cityName << ".\n";
        return;
    }
    cout << "\nArrivals into " << cityName << ":\n";
    printHeader();
    while (arr != NULL)
    {
        DisplayFlightInfo(arr);
        arr = arr->nextArrival;
    }
}

void dfsReachable(int cityIdx, bool visited[])
{
    visited[cityIdx] = true;

    FlightType *dep = cityList[cityIdx].nextDeparture;
    while (dep != NULL)
    {
        int nextIdx = findCityIndex(dep->endCity);
        if (nextIdx != -1 && !visited[nextIdx])
        {
            cout << "  - " << dep->endCity << "\n";
            dfsReachable(nextIdx, visited);
        }
        dep = dep->nextDeparture;
    }
}

void DisplayCitiesFrom(const char *startCity)
{
    int startIdx = findCityIndex(startCity);
    if (startIdx == -1)
    {
        cout << "City \"" << startCity << "\" not found.\n";
        return;
    }
    bool visited[MAXCITY] = {false};
    cout << "\nCities reachable from " << startCity << " (DFS):\n";
    dfsReachable(startIdx, visited);
}

void DisplayShortestPath(const char *startCity, const char *endCity)
{
    int src = findCityIndex(startCity);
    int dst = findCityIndex(endCity);
    if (src == -1 || dst == -1)
    {
        cout << "One or both cities not found in database.\n";
        return;
    }

    int dist[MAXCITY];
    int parent[MAXCITY];
    bool used[MAXCITY] = {false};

    for (int i = 0; i < MAXCITY; ++i)
    {
        dist[i] = INF;
        parent[i] = -1;
    }
    dist[src] = 0;

    for (int step = 0; step < MAXCITY; ++step)
    {
        int u = -1;
        int best = INF;
        for (int i = 0; i < MAXCITY; ++i)
        {
            if (!used[i] && cityList[i].cityName != NULL && dist[i] < best)
            {
                best = dist[i];
                u = i;
            }
        }
        if (u == -1 || u == dst)
            break;
        used[u] = true;

        FlightType *dep = cityList[u].nextDeparture;
        while (dep != NULL)
        {
            int v = findCityIndex(dep->endCity);
            if (v != -1 && !used[v])
            {
                int w = getDurationMinutes(dep->timeDepart, dep->timeArrival);
                if (dist[u] + w < dist[v])
                {
                    dist[v] = dist[u] + w;
                    parent[v] = u;
                }
            }
            dep = dep->nextDeparture;
        }
    }

    if (dist[dst] == INF)
    {
        cout << "No path exists from " << startCity << " to " << endCity << ".\n";
        return;
    }

    int path[MAXCITY];
    int len = 0;
    for (int cur = dst; cur != -1; cur = parent[cur])
    {
        path[len++] = cur;
    }

    cout << "\nShortest path (by flight time) from " << startCity << " to " << endCity << ":\n  ";
    for (int i = len - 1; i >= 0; --i)
    {
        cout << cityList[path[i]].cityName;
        if (i > 0)
            cout << " -> ";
    }
    cout << " (" << dist[dst] << " minutes total flight time)\n";
}

int findRoute(const char *startCity, const char *endCity, RouteType &route)
{
    route.nHops = 0;
    route.FlightNo1 = -1;
    route.FlightNo2 = -1;

    FlightType *depList = CityDepartureList(startCity);
    if (!depList)
        return -1;

    for (FlightType *f = depList; f != NULL; f = f->nextDeparture)
    {
        if (strcmp(f->endCity, endCity) == 0)
        {
            route.nHops = 1;
            route.FlightNo1 = f->FlightNo;
            route.FlightNo2 = -1;
            return 0;
        }
    }

    FlightType *arrList = CityArrivalList(endCity);
    if (!arrList)
        return -1;

    for (FlightType *f1 = depList; f1 != NULL; f1 = f1->nextDeparture)
    {
        for (FlightType *f2 = arrList; f2 != NULL; f2 = f2->nextArrival)
        {
            if (strcmp(f1->endCity, f2->startCity) == 0)
            {
                int layover = getLayoverMinutes(f1->timeArrival, f2->timeDepart);
                if (layover >= MINLAYOVER)
                {
                    route.nHops = 2;
                    route.FlightNo1 = f1->FlightNo;
                    route.FlightNo2 = f2->FlightNo;
                    return 0;
                }
            }
        }
    }

    return -1;
}

void printRoute(int ifExists, RouteType route)
{
    if (ifExists != 0)
    {
        cout << "  No valid route available.\n";
        return;
    }
    cout << "  Day (MMDD): " << setw(4) << setfill('0') << route.Day << setfill(' ')
         << " | Hops: " << route.nHops << "\n";
    FlightType *f1 = FlightByNumber(route.FlightNo1);
    if (f1)
    {
        cout << "    Leg 1: ";
        DisplayFlightInfo(f1);
    }
    if (route.nHops == 2)
    {
        FlightType *f2 = FlightByNumber(route.FlightNo2);
        if (f2)
        {
            cout << "    Leg 2: ";
            DisplayFlightInfo(f2);
        }
    }
}

ReservationType *MakeReserveNode(const char *firstName, const char *lastName,
                                 int tripType, RouteType route1, RouteType route2)
{
    ReservationType *node = new ReservationType;
    node->firstName = new char[strlen(firstName) + 1];
    strcpy(node->firstName, firstName);
    node->lastName = new char[strlen(lastName) + 1];
    strcpy(node->lastName, lastName);
    node->tripType = tripType;
    node->route1 = route1;
    node->route2 = route2;
    node->nextReserve = NULL;
    return node;
}

void insertReservationSorted(ReservationType *node)
{
    if (reserveHead == NULL)
    {
        reserveHead = reserveTail = node;
        return;
    }

    if (compareNames(node->lastName, node->firstName,
                     reserveHead->lastName, reserveHead->firstName) < 0)
    {
        node->nextReserve = reserveHead;
        reserveHead = node;
        return;
    }

    ReservationType *curr = reserveHead;
    while (curr->nextReserve != NULL &&
           compareNames(curr->nextReserve->lastName, curr->nextReserve->firstName,
                        node->lastName, node->firstName) <= 0)
    {
        curr = curr->nextReserve;
    }
    node->nextReserve = curr->nextReserve;
    curr->nextReserve = node;

    if (node->nextReserve == NULL)
    {
        reserveTail = node;
    }
}

void incrementRoutePassengers(const RouteType &route)
{
    FlightType *f1 = FlightByNumber(route.FlightNo1);
    if (f1)
        f1->noOfPassengers++;
    if (route.nHops == 2)
    {
        FlightType *f2 = FlightByNumber(route.FlightNo2);
        if (f2)
            f2->noOfPassengers++;
    }
}

void decrementRoutePassengers(const RouteType &route)
{
    FlightType *f1 = FlightByNumber(route.FlightNo1);
    if (f1 && f1->noOfPassengers > 0)
        f1->noOfPassengers--;
    if (route.nHops == 2)
    {
        FlightType *f2 = FlightByNumber(route.FlightNo2);
        if (f2 && f2->noOfPassengers > 0)
            f2->noOfPassengers--;
    }
}

void MakeReservation()
{
    char firstName[64], lastName[64], startCity[64], endCity[64];
    int tripType, day1, day2 = 0;

    cout << "First Name: ";
    cin >> firstName;
    cout << "Last Name: ";
    cin >> lastName;
    cout << "Departure City: ";
    cin >> startCity;
    cout << "Destination City: ";
    cin >> endCity;
    cout << "Trip Type (0 = ROUNDTRIP, 1 = ONEWAY): ";
    cin >> tripType;
    if (tripType != ROUNDTRIP && tripType != ONEWAY)
    {
        cout << "Invalid trip type.\n";
        return;
    }
    cout << "Departure Day (mmdd, e.g. 1225): ";
    cin >> day1;

    RouteType r1 = {day1, 0, -1, -1};
    RouteType r2 = {0, 0, -1, -1};

    if (findRoute(startCity, endCity, r1) != 0)
    {
        cout << "Sorry, the reservation system cannot find a route from "
             << startCity << " to " << endCity << ".\n";
        return;
    }
    r1.Day = day1;

    if (tripType == ROUNDTRIP)
    {
        cout << "Return Day (mmdd, e.g. 1230): ";
        cin >> day2;
        if (findRoute(endCity, startCity, r2) != 0)
        {
            cout << "Sorry, the reservation system cannot find a return route from "
                 << endCity << " to " << startCity << ".\n";
            return;
        }
        r2.Day = day2;
    }

    ReservationType *node = MakeReserveNode(firstName, lastName, tripType, r1, r2);
    insertReservationSorted(node);
    incrementRoutePassengers(r1);
    if (tripType == ROUNDTRIP)
        incrementRoutePassengers(r2);

    cout << "\nReservation confirmed for " << firstName << " " << lastName << "!\n";
    printRoute(0, r1);
    if (tripType == ROUNDTRIP)
    {
        cout << "  Return:\n";
        printRoute(0, r2);
    }
}

void PrintReservation(ReservationType *pReserve)
{
    if (!pReserve)
        return;
    cout << "\nPassenger: " << pReserve->lastName << ", " << pReserve->firstName
         << " | Trip: " << (pReserve->tripType == ROUNDTRIP ? "ROUNDTRIP" : "ONEWAY") << "\n";
    cout << "  Outbound:\n";
    printRoute(0, pReserve->route1);
    if (pReserve->tripType == ROUNDTRIP)
    {
        cout << "  Return:\n";
        printRoute(0, pReserve->route2);
    }
}

void PrintAllReservations()
{
    if (reserveHead == NULL)
    {
        cout << "No reservations in the database.\n";
        return;
    }
    cout << "\n=== All Reservations (Sorted by Last Name, First Name) ===\n";
    for (ReservationType *curr = reserveHead; curr != NULL; curr = curr->nextReserve)
    {
        PrintReservation(curr);
    }
}

void PrintSchedule()
{
    char firstName[64], lastName[64];
    cout << "First Name: ";
    cin >> firstName;
    cout << "Last Name: ";
    cin >> lastName;

    bool found = false;
    for (ReservationType *curr = reserveHead; curr != NULL; curr = curr->nextReserve)
    {
        if (strcmp(curr->firstName, firstName) == 0 &&
            strcmp(curr->lastName, lastName) == 0)
        {
            PrintReservation(curr);
            found = true;
        }
    }
    if (!found)
    {
        cout << "No reservation found for " << firstName << " " << lastName << ".\n";
    }
}

void DeleteReserve()
{
    char firstName[64], lastName[64];
    cout << "First Name: ";
    cin >> firstName;
    cout << "Last Name: ";
    cin >> lastName;

    ReservationType *curr = reserveHead;
    ReservationType *prev = NULL;
    while (curr != NULL)
    {
        if (strcmp(curr->firstName, firstName) == 0 &&
            strcmp(curr->lastName, lastName) == 0)
        {
            decrementRoutePassengers(curr->route1);
            if (curr->tripType == ROUNDTRIP)
            {
                decrementRoutePassengers(curr->route2);
            }

            if (prev == NULL)
            {
                reserveHead = curr->nextReserve;
            }
            else
            {
                prev->nextReserve = curr->nextReserve;
            }
            if (curr == reserveTail)
            {
                reserveTail = prev;
            }

            delete[] curr->firstName;
            delete[] curr->lastName;
            delete curr;

            cout << "Reservation deleted for " << firstName << " " << lastName << ".\n";
            return;
        }
        prev = curr;
        curr = curr->nextReserve;
    }
    cout << "Reservation not found for " << firstName << " " << lastName << ".\n";
}

bool routeContainsFlight(const RouteType &route, int FlightNo)
{
    if (route.nHops >= 1 && route.FlightNo1 == FlightNo)
        return true;
    if (route.nHops == 2 && route.FlightNo2 == FlightNo)
        return true;
    return false;
}

void PrintPassengers(int FlightNo)
{
    FlightType *flight = FlightByNumber(FlightNo);
    if (!flight)
    {
        cout << "Flight " << FlightNo << " not found.\n";
        return;
    }
    cout << "\nPassengers on Flight " << FlightNo
         << " (" << flight->startCity << " -> " << flight->endCity << ") "
         << "[Total: " << flight->noOfPassengers << "]:\n";

    int count = 0;
    for (ReservationType *curr = reserveHead; curr != NULL; curr = curr->nextReserve)
    {
        bool onOutbound = routeContainsFlight(curr->route1, FlightNo);
        bool onReturn = (curr->tripType == ROUNDTRIP) && routeContainsFlight(curr->route2, FlightNo);
        if (onOutbound || onReturn)
        {
            ++count;
            cout << "  " << count << ". " << curr->lastName << ", " << curr->firstName << "\n";
        }
    }
    if (count == 0)
    {
        cout << "  (No passengers booked on this flight)\n";
    }
}

void cleanupAll()
{
    for (int i = 0; i < flightCount; ++i)
    {
        FlightType *f = flightList[i].flight;
        if (f)
        {
            delete[] f->startCity;
            delete[] f->endCity;
            delete f;
        }
    }
    flightCount = 0;

    for (int i = 0; i < MAXCITY; ++i)
    {
        if (cityList[i].cityName != NULL)
        {
            delete[] cityList[i].cityName;
            cityList[i].cityName = NULL;
        }
    }

    ReservationType *curr = reserveHead;
    while (curr != NULL)
    {
        ReservationType *nxt = curr->nextReserve;
        delete[] curr->firstName;
        delete[] curr->lastName;
        delete curr;
        curr = nxt;
    }
    reserveHead = reserveTail = NULL;
}

int main()
{
    ReadFlightData();

    int choice;
    while (true)
    {
        cout << "\n=== Airline Reservation System ===\n"
             << "1.  Show all cities serviced \n"
             << "2.  Show flight departures for a city \n"
             << "3.  Show flight arrivals for a city \n"
             << "4.  Show all cities reachable from a city \n"
             << "5.  Show shortest path between two cities \n"
             << "6.  Find a route between two cities \n"
             << "7.  Make a reservation for a passenger \n"
             << "8.  Print a passenger's reservation schedule\n"
             << "9.  Delete a passenger's reservation\n"
             << "10. Print passengers of a flight \n"
             << "11. Display all flights \n"
             << "12. Display all reservations \n"
             << "0.  Exit\n"
             << "Enter choice: ";
        if (!(cin >> choice))
            break;
        if (choice == 0)
            break;

        if (choice == 1)
        {
            DisplayAllCities();
        }
        else if (choice == 2)
        {
            char city[64];
            cout << "Enter city: ";
            cin >> city;
            DisplayDepartureList(city);
        }
        else if (choice == 3)
        {
            char city[64];
            cout << "Enter city: ";
            cin >> city;
            DisplayArrivalList(city);
        }
        else if (choice == 4)
        {
            char city[64];
            cout << "Enter start city: ";
            cin >> city;
            DisplayCitiesFrom(city);
        }
        else if (choice == 5)
        {
            char src[64], dst[64];
            cout << "Enter start city and end city: ";
            cin >> src >> dst;
            DisplayShortestPath(src, dst);
        }
        else if (choice == 6)
        {
            char src[64], dst[64];
            cout << "Enter start city and end city: ";
            cin >> src >> dst;
            RouteType route = {0, 0, -1, -1};
            int res = findRoute(src, dst, route);
            printRoute(res, route);
        }
        else if (choice == 7)
        {
            MakeReservation();
        }
        else if (choice == 8)
        {
            PrintSchedule();
        }
        else if (choice == 9)
        {
            DeleteReserve();
        }
        else if (choice == 10)
        {
            int fno;
            cout << "Enter Flight Number: ";
            cin >> fno;
            PrintPassengers(fno);
        }
        else if (choice == 11)
        {
            DisplayAllFlightsData();
        }
        else if (choice == 12)
        {
            PrintAllReservations();
        }
        else
        {
            cout << "Invalid choice.\n";
        }
    }

    cleanupAll();
    return 0;
}
