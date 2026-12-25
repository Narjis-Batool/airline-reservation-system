
#include <iostream> // cin, cout
#include <iomanip>  // setw, left, setfill (for neat tabular formatting)
#include <cstring>  // strlen, strcpy, strcmp (C-style string operations)
#include <cstdlib>  // standard utilities
#include <climits>  // integer limits

using namespace std;

// ============================================================================
//  CONSTANTS & MACROS (Exact names required by PROJECT (2).pdf)
// ============================================================================
#define MAXCITY 30     // Maximum number of unique cities in hash table
#define MAXFLIGHT 200  // Maximum number of flights in flightList[]
#define ROUNDTRIP 0    // Flag: passenger wants outbound + return trip
#define ONEWAY 1       // Flag: passenger wants outbound trip only
#define MINLAYOVER 30  // Minimum gap (minutes) between connecting flights
#define INF 1000000000 // "Infinity" sentinel used in Dijkstra's algorithm

// ============================================================================
//  DATA STRUCTURES — FLIGHT SCHEDULE DATABASE
// ============================================================================

// Represents ONE flight in the system.
// NOTE ON MULTI-LIST DESIGN:
//   A single FlightType node allocated ONCE on the heap with `new` is
//   simultaneously linked into THREE places:
//     1. Its origin city's departure list  (via `nextDeparture`)
//     2. Its destination city's arrival list (via `nextArrival`)
//     3. The global sorted flightList[] array (via `FlightNumberListType.flight`)
//   That means updating `noOfPassengers` on a flight automatically reflects
//   everywhere without duplicating data!
struct FlightType
{
    int FlightNo;              // Unique flight identifier (e.g., 111, 222)
    char *startCity;           // Dynamically allocated C-string for origin city
    int timeDepart;            // Departure time in 24h hhmm format (e.g., 700 = 07:00)
    char *endCity;             // Dynamically allocated C-string for destination city
    int timeArrival;           // Arrival time in 24h hhmm format (e.g., 830 = 08:30)
    int noOfPassengers;        // Live count of passengers booked on this flight
    FlightType *nextDeparture; // Pointer to next later departure from startCity
    FlightType *nextArrival;   // Pointer to next later arrival into endCity
};

// One slot (bucket) inside the cityList[] hash table.
struct CityListType
{
    char *cityName;            // NULL means this hash slot is empty/unused
    FlightType *nextDeparture; // Head of sorted linked list of outgoing flights
    FlightType *nextArrival;   // Head of sorted linked list of incoming flights
};

// One entry inside the sorted flightList[] array (for fast lookup by FlightNo).
struct FlightNumberListType
{
    int FlightNo;       // Flight number (used as the sort & search key)
    FlightType *flight; // Pointer to the actual FlightType node on the heap
};

// ============================================================================
//  DATA STRUCTURES — PASSENGER SCHEDULE DATABASE
// ============================================================================

// Stores one leg of travel (either outbound OR return).
// Supports either a direct flight (nHops == 1) or a 1-stop trip (nHops == 2).
struct RouteType
{
    int Day;       // Travel date in mmdd format (e.g., 1225 = Dec 25)
    int nHops;     // 1 = direct flight, 2 = one connecting stop
    int FlightNo1; // Flight number of the first (or only) leg
    int FlightNo2; // Flight number of the second leg (-1 if direct)
};

// Represents ONE passenger reservation node in the sorted linked list.
struct ReservationType
{
    char *firstName;              // Dynamically allocated passenger first name
    char *lastName;               // Dynamically allocated passenger last name
    int tripType;                 // ROUNDTRIP (0) or ONEWAY (1)
    RouteType route1;             // Outbound route (always used)
    RouteType route2;             // Return route (only used if tripType == ROUNDTRIP)
    ReservationType *nextReserve; // Pointer to next reservation (alphabetical order)
};

// ============================================================================
//  GLOBAL DATABASE INSTANCES
// ============================================================================
CityListType cityList[MAXCITY];             // Hash table of all serviced cities
FlightNumberListType flightList[MAXFLIGHT]; // Sorted array of all flights by FlightNo
int flightCount = 0;                        // Current number of flights stored

ReservationType *reserveHead = NULL; // First node in sorted reservation list
ReservationType *reserveTail = NULL; // Last node in sorted reservation list

// ============================================================================
//  TIME & HASH UTILITY FUNCTIONS
// ============================================================================

// DJB2 String Hash Function:
//   Maps a city name string (like "Lahore") to an array index [0, MAXCITY - 1].
//   Starting seed 5381 and multiplying by 33 ((h << 5) + h) spreads strings evenly
//   to reduce collisions in the hash table.
int Hash(const char *cityName)
{
    unsigned long h = 5381;
    int c;
    while ((c = *cityName++))
    {
        h = ((h << 5) + h) + c; // Equivalent to: h = h * 33 + c
    }
    return static_cast<int>(h % MAXCITY);
}

// Converts hhmm time format (e.g., 1230) into total minutes since midnight (750).
// Why? You cannot subtract 830 - 750 directly because 60 minutes = 1 hour, not 100!
int toMinutes(int hhmm)
{
    int h = hhmm / 100; // Extract hours   (e.g., 1230 / 100 = 12)
    int m = hhmm % 100; // Extract minutes (e.g., 1230 % 100 = 30)
    return h * 60 + m;
}

// Computes how long a flight takes in minutes.
// Handles overnight flights (e.g., depart 2300, arrive 0100) by adding 1440 (24h).
int getDurationMinutes(int timeDepart, int timeArrival)
{
    int d = toMinutes(timeDepart);
    int a = toMinutes(timeArrival);
    if (a < d)
        a += 1440; // Crossed midnight -> add 24 hours in minutes
    return a - d;
}

// Computes layover wait time in minutes between Flight 1 arriving and Flight 2 departing.
int getLayoverMinutes(int arrTime1, int depTime2)
{
    int a1 = toMinutes(arrTime1);
    int d2 = toMinutes(depTime2);
    if (d2 < a1)
        d2 += 1440; // Next-day connection -> add 24 hours in minutes
    return d2 - a1;
}

// Sets every slot in cityList[] to "empty" before inserting any flights.
void initCityList()
{
    for (int i = 0; i < MAXCITY; ++i)
    {
        cityList[i].cityName = NULL;
        cityList[i].nextDeparture = NULL;
        cityList[i].nextArrival = NULL;
    }
}

// ============================================================================
//  HASH TABLE & SORTED INSERTION HELPERS
// ============================================================================

// Searches for `cityName` in cityList[] using Linear Probing.
// If the city already exists, returns its index.
// If not, allocates space with `new char[...]` and inserts it into the first NULL slot.
// Returns -1 only if the entire hash table is completely full (MAXCITY reached).
int findOrInsertCity(const char *cityName)
{
    int iSave = Hash(cityName); // Remember where we started so we can detect a full loop
    int i = iSave;

    // Walk forward until we hit an empty (NULL) slot
    while (cityList[i].cityName != NULL)
    {
        if (strcmp(cityName, cityList[i].cityName) == 0)
        {
            return i; // City already exists in hash table!
        }
        i = (i + 1) % MAXCITY; // Wrap around to index 0 if we pass MAXCITY - 1
        if (i == iSave)
            return -1; // We looped all the way around -> table is full
    }

    // Empty slot found -> allocate C-string on heap (+1 for null terminator '\0')
    cityList[i].cityName = new char[strlen(cityName) + 1];
    strcpy(cityList[i].cityName, cityName);
    cityList[i].nextDeparture = NULL;
    cityList[i].nextArrival = NULL;
    return i;
}

// Read-only lookup: returns the hash table index of `cityName`, or -1 if not found.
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

// Alphabetical comparator for two passengers:
//   Primary sort key   : lastName
//   Secondary sort key : firstName (used only when last names are identical)
// Returns < 0 if person 1 comes before person 2, 0 if identical, > 0 otherwise.
int compareNames(const char *last1, const char *first1,
                 const char *last2, const char *first2)
{
    int cmp = strcmp(last1, last2);
    if (cmp != 0)
        return cmp;
    return strcmp(first1, first2);
}

// Inserts a flight into flightList[] while keeping the array sorted by FlightNo.
// Uses insertion-sort shifting so FlightByNumber() can always run Binary Search.
void insertIntoFlightList(FlightType *flight)
{
    if (flightCount >= MAXFLIGHT)
    {
        cout << "Flight list is full!\n";
        return;
    }
    int pos = flightCount;
    // Shift all entries with a larger FlightNo one slot to the right
    while (pos > 0 && flightList[pos - 1].FlightNo > flight->FlightNo)
    {
        flightList[pos] = flightList[pos - 1];
        --pos;
    }
    flightList[pos].FlightNo = flight->FlightNo;
    flightList[pos].flight = flight;
    ++flightCount;
}

// Inserts `flight` into a city's departure linked list in ascending order of timeDepart.
void insertDepartureSorted(int cityIdx, FlightType *flight)
{
    FlightType *head = cityList[cityIdx].nextDeparture;

    // Case 1: Empty list OR new flight departs earlier than the current head
    if (head == NULL || flight->timeDepart < head->timeDepart)
    {
        flight->nextDeparture = head;
        cityList[cityIdx].nextDeparture = flight;
        return;
    }

    // Case 2: Walk forward until we find the exact insertion point
    FlightType *curr = head;
    while (curr->nextDeparture != NULL && curr->nextDeparture->timeDepart <= flight->timeDepart)
    {
        curr = curr->nextDeparture;
    }
    flight->nextDeparture = curr->nextDeparture;
    curr->nextDeparture = flight;
}

// Inserts `flight` into a city's arrival linked list in ascending order of timeArrival.
void insertArrivalSorted(int cityIdx, FlightType *flight)
{
    FlightType *head = cityList[cityIdx].nextArrival;

    // Case 1: Empty list OR new flight arrives earlier than the current head
    if (head == NULL || flight->timeArrival < head->timeArrival)
    {
        flight->nextArrival = head;
        cityList[cityIdx].nextArrival = flight;
        return;
    }

    // Case 2: Walk forward until we find the exact insertion point
    FlightType *curr = head;
    while (curr->nextArrival != NULL && curr->nextArrival->timeArrival <= flight->timeArrival)
    {
        curr = curr->nextArrival;
    }
    flight->nextArrival = curr->nextArrival;
    curr->nextArrival = flight;
}

// ============================================================================
//  REQUIRED FLIGHT DATABASE FUNCTIONS (Tasks 1 - 6)
// ============================================================================

// Creates ONE FlightType node on the heap, allocates its city name strings with
// `new char[...]`, and links it into all 3 structures (departures, arrivals, flightList).
FlightType *MakeFlightNode(int FlightNo, const char *startCity, int timeDepart,
                           const char *endCity, int timeArrival)
{
    FlightType *node = new FlightType;

    // Populate fields & allocate exact-sized C-strings (+1 for '\0')
    node->FlightNo = FlightNo;
    node->startCity = new char[strlen(startCity) + 1];
    strcpy(node->startCity, startCity);
    node->timeDepart = timeDepart;
    node->endCity = new char[strlen(endCity) + 1];
    strcpy(node->endCity, endCity);
    node->timeArrival = timeArrival;
    node->noOfPassengers = 0; // Brand new flight starts with 0 passengers
    node->nextDeparture = NULL;
    node->nextArrival = NULL;

    // Link into: (1) origin departure list, (2) destination arrival list, (3) sorted flightList
    int startIdx = findOrInsertCity(startCity);
    int endIdx = findOrInsertCity(endCity);
    if (startIdx != -1)
        insertDepartureSorted(startIdx, node);
    if (endIdx != -1)
        insertArrivalSorted(endIdx, node);
    insertIntoFlightList(node);

    return node;
}

// Populates the flight database with initial sample flights (includes PDF examples).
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

// Prints ONE flight as a formatted table row.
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

// Prints ALL flights in the database in order of FlightNo.
void DisplayAllFlightsData()
{
    cout << "\n"
         << left << setw(10) << "FlightNo"
         << setw(14) << "StartCity"
         << setw(10) << "Depart"
         << setw(14) << "EndCity"
         << setw(10) << "Arrival"
         << "Passengers\n";
    cout << string(68, '-') << "\n";
    for (int i = 0; i < flightCount; ++i)
    {
        DisplayFlightInfo(flightList[i].flight);
    }
}

// Finds a FlightType* given its FlightNo using BINARY SEARCH on sorted flightList[].
// Runs in O(log F) time. Returns NULL if the flight number does not exist.
FlightType *FlightByNumber(int FlightNo)
{
    int leftIdx = 0, rightIdx = flightCount - 1;
    while (leftIdx <= rightIdx)
    {
        int mid = leftIdx + (rightIdx - leftIdx) / 2; // Avoids integer overflow
        if (flightList[mid].FlightNo == FlightNo)
        {
            return flightList[mid].flight; // Found!
        }
        else if (flightList[mid].FlightNo < FlightNo)
        {
            leftIdx = mid + 1; // Search right half
        }
        else
        {
            rightIdx = mid - 1; // Search left half
        }
    }
    return NULL; // Not found
}

// TASK 1: Displays every active city in the hash table along with its bucket index.
void DisplayAllCities()
{
    cout << "\n"
         << left << setw(10) << "HashIdx" << "City Name\n";
    cout << string(30, '-') << "\n";
    for (int i = 0; i < MAXCITY; ++i)
    {
        if (cityList[i].cityName != NULL)
        { // Skip empty hash slots
            cout << left << setw(10) << i << cityList[i].cityName << "\n";
        }
    }
}

// Returns the head of the sorted departure linked list for `cityName` (or NULL).
FlightType *CityDepartureList(const char *cityName)
{
    int iSave = Hash(cityName);
    int i = iSave;
    while (cityList[i].cityName != NULL)
    {
        if (strcmp(cityName, cityList[i].cityName) == 0)
        {
            return cityList[i].nextDeparture;
        }
        i = (i + 1) % MAXCITY;
        if (i == iSave)
            return NULL;
    }
    return NULL;
}

// Returns the head of the sorted arrival linked list for `cityName` (or NULL).
FlightType *CityArrivalList(const char *cityName)
{
    int iSave = Hash(cityName);
    int i = iSave;
    while (cityList[i].cityName != NULL)
    {
        if (strcmp(cityName, cityList[i].cityName) == 0)
        {
            return cityList[i].nextArrival;
        }
        i = (i + 1) % MAXCITY;
        if (i == iSave)
            return NULL;
    }
    return NULL;
}

// TASK 2: Displays all departures from `cityName` (already sorted by departure time).
void DisplayDepartureList(const char *cityName)
{
    FlightType *dep = CityDepartureList(cityName);
    if (!dep)
    {
        cout << "No departures found for " << cityName << ".\n";
        return;
    }
    cout << "\nDepartures from " << cityName << ":\n";
    cout << left << setw(10) << "FlightNo"
         << setw(14) << "StartCity"
         << setw(10) << "Depart"
         << setw(14) << "EndCity"
         << setw(10) << "Arrival"
         << "Passengers\n";
    cout << string(68, '-') << "\n";
    while (dep != NULL)
    {
        DisplayFlightInfo(dep);
        dep = dep->nextDeparture; // Move to next later departure
    }
}

// TASK 3: Displays all arrivals into `cityName` (already sorted by arrival time).
void DisplayArrivalList(const char *cityName)
{
    FlightType *arr = CityArrivalList(cityName);
    if (!arr)
    {
        cout << "No arrivals found for " << cityName << ".\n";
        return;
    }
    cout << "\nArrivals into " << cityName << ":\n";
    cout << left << setw(10) << "FlightNo"
         << setw(14) << "StartCity"
         << setw(10) << "Depart"
         << setw(14) << "EndCity"
         << setw(10) << "Arrival"
         << "Passengers\n";
    cout << string(68, '-') << "\n";
    while (arr != NULL)
    {
        DisplayFlightInfo(arr);
        arr = arr->nextArrival; // Move to next later arrival
    }
}

// Recursive helper for TASK 4: Depth-First Search (DFS) on the city graph.
// `visited[]` prevents infinite loops when flights form cycles (e.g., LHE->KHI->ISB->LHE).
void dfsReachable(int cityIdx, bool visited[])
{
    visited[cityIdx] = true; // Mark current city as visited

    // Explore every outgoing flight (edge) from this city
    FlightType *dep = cityList[cityIdx].nextDeparture;
    while (dep != NULL)
    {
        int nextIdx = findCityIndex(dep->endCity);
        if (nextIdx != -1 && !visited[nextIdx])
        {
            cout << "  - " << dep->endCity << "\n";
            dfsReachable(nextIdx, visited); // Recurse deeper
        }
        dep = dep->nextDeparture;
    }
}

// TASK 4: Prints every city reachable from `startCity` using DFS.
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

// TASK 5: Finds and prints the shortest path (by total flight time) using
// Dijkstra's Shortest Path Algorithm.
void DisplayShortestPath(const char *startCity, const char *endCity)
{
    int src = findCityIndex(startCity);
    int dst = findCityIndex(endCity);
    if (src == -1 || dst == -1)
    {
        cout << "One or both cities not found in database.\n";
        return;
    }

    int dist[MAXCITY];            // Best known flight time from `src` to city `i`
    int parent[MAXCITY];          // Previous city on the shortest path (for backtracking)
    bool used[MAXCITY] = {false}; // True once city `i`'s shortest distance is finalized

    // Step 1: Initialize all distances to infinity, except source = 0
    for (int i = 0; i < MAXCITY; ++i)
    {
        dist[i] = INF;
        parent[i] = -1;
    }
    dist[src] = 0;

    // Step 2: Repeatedly pick the unvisited city `u` with the smallest distance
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
            break;      // No more reachable cities OR reached destination
        used[u] = true; // Finalize city `u`

        // Step 3: Relax all outgoing flights (edges) from city `u`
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

    // Step 4: Check if destination was actually reached
    if (dist[dst] == INF)
    {
        cout << "No path exists from " << startCity << " to " << endCity << ".\n";
        return;
    }

    // Step 5: Reconstruct path backwards from `dst` to `src` using parent[]
    int path[MAXCITY];
    int len = 0;
    for (int cur = dst; cur != -1; cur = parent[cur])
    {
        path[len++] = cur;
    }

    cout << "\nShortest path (by flight time) from " << startCity << " to " << endCity << ":\n  ";
    for (int i = len - 1; i >= 0; --i)
    { // Print in reverse so source comes first
        cout << cityList[path[i]].cityName;
        if (i > 0)
            cout << " -> ";
    }
    cout << " (" << dist[dst] << " minutes total flight time)\n";
}

// TASK 6: Searches for a valid route between `startCity` and `endCity`.
//   Priority 1: Direct flight (nHops = 1)
//   Priority 2: 1-stop connecting flight (nHops = 2) with layover >= MINLAYOVER (30 min)
// Returns 0 if a route is found (and fills `route`), or -1 if no route exists.
int findRoute(const char *startCity, const char *endCity, RouteType &route)
{
    route.nHops = 0;
    route.FlightNo1 = -1;
    route.FlightNo2 = -1;

    FlightType *depList = CityDepartureList(startCity);
    if (!depList)
        return -1;

    // 1. Prefer direct flights first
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

    // 2. Otherwise compare departures of startCity with arrivals of endCity
    FlightType *arrList = CityArrivalList(endCity);
    if (!arrList)
        return -1;

    for (FlightType *f1 = depList; f1 != NULL; f1 = f1->nextDeparture)
    {
        for (FlightType *f2 = arrList; f2 != NULL; f2 = f2->nextArrival)
        {
            // Do both flights meet at the same connecting city?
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

    return -1; // No direct or 1-stop route available
}

// Prints the flight(s) inside a RouteType struct.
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

// ============================================================================
//  PASSENGER SCHEDULE DATABASE FUNCTIONS (Tasks 7 - 10)
// ============================================================================

// Allocates a ReservationType node on the heap with dynamic C-strings for names.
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

// Inserts a reservation node into the singly linked list ALWAYS sorted by
// (lastName, then firstName). Keeps both `reserveHead` and `reserveTail` accurate.
void insertReservationSorted(ReservationType *node)
{
    // Case 1: List is empty -> new node is both head and tail
    if (reserveHead == NULL)
    {
        reserveHead = reserveTail = node;
        return;
    }

    // Case 2: New node belongs strictly before current head
    if (compareNames(node->lastName, node->firstName,
                     reserveHead->lastName, reserveHead->firstName) < 0)
    {
        node->nextReserve = reserveHead;
        reserveHead = node;
        return;
    }

    // Case 3: Walk forward to insert in middle or at end
    ReservationType *curr = reserveHead;
    while (curr->nextReserve != NULL &&
           compareNames(curr->nextReserve->lastName, curr->nextReserve->firstName,
                        node->lastName, node->firstName) <= 0)
    {
        curr = curr->nextReserve;
    }
    node->nextReserve = curr->nextReserve;
    curr->nextReserve = node;

    // If inserted at the very end, update reserveTail
    if (node->nextReserve == NULL)
    {
        reserveTail = node;
    }
}

// Adds +1 passenger count to every flight leg inside `route`.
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

// Subtracts -1 passenger count (never below 0) from every flight leg inside `route`.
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

// TASK 7: Interactive reservation creator (supports ONEWAY and ROUNDTRIP).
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

    // Find outbound route
    if (findRoute(startCity, endCity, r1) != 0)
    {
        cout << "Sorry, the reservation system cannot find a route from "
             << startCity << " to " << endCity << ".\n";
        return;
    }
    r1.Day = day1;

    // If round-trip, also find a valid return route before saving anything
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

    // Create node, insert alphabetically, and update flight passenger counts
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

// Prints a single passenger reservation node.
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

// Walks the linked list from head to tail and prints every reservation.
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

// TASK 8: Prompts for a passenger's full name and prints their reservation schedule.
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

// TASK 9: Deletes a passenger's reservation node, frees its heap memory,
// updates reserveHead/reserveTail, and decrements flight passenger counts.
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
            // Update flight passenger counts first
            decrementRoutePassengers(curr->route1);
            if (curr->tripType == ROUNDTRIP)
            {
                decrementRoutePassengers(curr->route2);
            }

            // Unlink node from singly linked list
            if (prev == NULL)
            {
                reserveHead = curr->nextReserve; // Deleted node was the head
            }
            else
            {
                prev->nextReserve = curr->nextReserve;
            }
            if (curr == reserveTail)
            {
                reserveTail = prev; // Deleted node was the tail
            }

            // Free dynamic memory in reverse order of allocation (prevents leaks!)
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

// Helper: returns true if `FlightNo` appears in leg 1 or leg 2 of `route`.
bool routeContainsFlight(const RouteType &route, int FlightNo)
{
    if (route.nHops >= 1 && route.FlightNo1 == FlightNo)
        return true;
    if (route.nHops == 2 && route.FlightNo2 == FlightNo)
        return true;
    return false;
}

// TASK 10: Prints all passengers booked on a given FlightNo in alphabetical order
// of last name. Because reserveHead is ALWAYS kept sorted by last name, a single
// linear scan automatically prints them in sorted order!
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

// ============================================================================
//  MEMORY CLEANUP (Prevents all memory leaks on exit)
// ============================================================================
void cleanupAll()
{
    // 1. Free all FlightType nodes and their C-strings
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

    // 2. Free all city name C-strings inside the hash table
    for (int i = 0; i < MAXCITY; ++i)
    {
        if (cityList[i].cityName != NULL)
        {
            delete[] cityList[i].cityName;
            cityList[i].cityName = NULL;
        }
    }

    // 3. Free all ReservationType nodes and their passenger name C-strings
    ReservationType *curr = reserveHead;
    while (curr != NULL)
    {
        ReservationType *nxt = curr->nextReserve; // Save next pointer BEFORE deleting!
        delete[] curr->firstName;
        delete[] curr->lastName;
        delete curr;
        curr = nxt;
    }
    reserveHead = reserveTail = NULL;
}

// ============================================================================
//  MAIN PROGRAM — INTERACTIVE MENU
// ============================================================================
int main()
{
    ReadFlightData(); // Load initial flight network into memory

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
            break; // Stop safely on EOF or non-numeric input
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

    cleanupAll(); // Release all heap memory before program terminates
    return 0;
}
