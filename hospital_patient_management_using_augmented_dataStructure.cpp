#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <stdexcept>
#include <limits>

using namespace std;

// Represents a patient with ID, name, priority, and arrival time.
struct Patient {
    int patient_id;
    string name;
    int priority; // [1..10]
    long long arrival; // smaller = earlier

    // Comparator defining priority: Higher numerical priority first, then earlier arrival.
    bool operator<(const Patient& other) const {
        if (priority != other.priority) {
            return priority < other.priority;
        }
        return arrival > other.arrival;
    }
};

// Manages the patient priority queue using an augmented max-heap.
class PatientPriorityQueue {
private:
    vector<Patient> heap;
    unordered_map<int, int> id_to_heap_index;
    unordered_map<int, Patient> served_patients_record;
    unordered_map<string, vector<int>> name_to_ids_map;
    int next_patient_id = 1;

    // Calculates the parent index in the heap.
    int parent(int i) { return (i - 1) / 2; }
    // Calculates the left child index in the heap.
    int left_child(int i) { return 2 * i + 1; }
    // Calculates the right child index in the heap.
    int right_child(int i) { return 2 * i + 2; }

    // Updates the map that tracks an ID's location in the heap.
    void update_id_in_map(int patient_id, int new_index) {
        id_to_heap_index[patient_id] = new_index;
    }

    // Swaps two patients in the heap and updates their indices in the ID map.
    void swap_patients(int i, int j) {
        if (i == j) return;
        update_id_in_map(heap[i].patient_id, j);
        update_id_in_map(heap[j].patient_id, i);
        swap(heap[i], heap[j]);
    }

    // Restores heap property by moving an element up the heap.
    void sift_up(int i) {
        while (i > 0 && heap[parent(i)] < heap[i]) {
            swap_patients(i, parent(i));
            i = parent(i);
        }
    }

    // Restores heap property by moving an element down the heap.
    void sift_down(int i) {
        int max_index = i;
        int l = left_child(i);
        if (l < heap.size() && heap[i] < heap[l]) max_index = l;
        int r = right_child(i);
        if (r < heap.size() && heap[max_index] < heap[r]) max_index = r;
        if (i != max_index) {
            swap_patients(i, max_index);
            sift_down(max_index);
        }
    }

    // Removes a patient at a specific index from the heap and re-heapifies.
    void remove_from_heap(int i) {
        id_to_heap_index.erase(heap[i].patient_id);
        if (i == heap.size() - 1) {
            heap.pop_back();
            return;
        }
        heap[i] = heap.back();
        heap.pop_back();
        update_id_in_map(heap[i].patient_id, i);

        if (i > 0 && heap[parent(i)] < heap[i]) {
            sift_up(i);
        } else {
            sift_down(i);
        }
    }

    // Cleans up the name-to-ID map when a patient is permanently removed.
    void remove_id_from_name_map(const string& name, int patient_id) {
        auto it = name_to_ids_map.find(name);
        if (it != name_to_ids_map.end()) {
            auto& ids = it->second;
            ids.erase(remove(ids.begin(), ids.end(), patient_id), ids.end());
            if (ids.empty()) {
                name_to_ids_map.erase(it);
            }
        }
    }

public:
    // Checks if the waiting queue (heap) is empty.
    bool waiting_empty() const { return heap.empty(); }
    // Checks if the served patient record is empty.
    bool served_empty() const { return served_patients_record.empty(); }

    // Adds a new patient to the waiting queue.
    int add(const string& name, int priority, long long arrival) {
        Patient p = {next_patient_id++, name, priority, arrival};

        heap.push_back(p);
        int index = heap.size() - 1;
        id_to_heap_index[p.patient_id] = index;
        name_to_ids_map[p.name].push_back(p.patient_id);
        sift_up(index);

        return p.patient_id;
    }

    // Serves the highest-priority patient, moving them to the served record.
    Patient serve() {
        if (waiting_empty()) {
            throw runtime_error("Cannot serve from an empty waiting queue.");
        }
        Patient p = heap[0];
        served_patients_record[p.patient_id] = p;
        remove_from_heap(0);
        return p;
    }

    // Removes a specific patient from the waiting queue by their ID.
    bool remove_from_waiting(int patient_id) {
        auto it = id_to_heap_index.find(patient_id);
        if (it == id_to_heap_index.end()) {
            return false;
        }
        remove_from_heap(it->second);
        return true;
    }

    // Permanently removes a patient's record from the served list.
    bool discharge_served(int patient_id) {
        auto it = served_patients_record.find(patient_id);
        if (it == served_patients_record.end()) {
            return false;
        }
        string name = it->second.name;
        served_patients_record.erase(it);
        remove_id_from_name_map(name, patient_id);
        return true;
    }

    // Finds all patient IDs associated with a given name.
    vector<int> find_ids_by_name(const string& name) const {
        auto it = name_to_ids_map.find(name);
        if (it != name_to_ids_map.end()) {
            return it->second;
        }
        return {};
    }

    // Updates the priority of a patient in the waiting queue and restores heap order.
    bool update_priority(int patient_id, int new_priority) {
        auto it = id_to_heap_index.find(patient_id);
        if (it == id_to_heap_index.end()) {
            return false;
        }

        int index = it->second;
        int old_priority = heap[index].priority;

        if (old_priority == new_priority) {
            return true;
        }

        heap[index].priority = new_priority;

        if (new_priority > old_priority) {
            sift_up(index);
        } else {
            sift_down(index);
        }

        return true;
    }

    // Displays all patients currently in the waiting queue, in service order.
    void display_waiting() const {
        if (waiting_empty()) {
            cout << "No patients in waiting queue.\n";
            return;
        }
        cout << "Patients in waiting queue (service order):\n";
        vector<Patient> display_copy = heap;
        std::sort_heap(display_copy.begin(), display_copy.end());

        for (auto it = display_copy.rbegin(); it != display_copy.rend(); ++it) {
            const Patient& p = *it;
            cout << "  ID: " << p.patient_id << ", Name: " << p.name
                 << " (priority " << p.priority << ", arrival #" << p.arrival << ")\n";
        }
    }

    // Displays all patients who have been served but not yet discharged.
    void display_served() const {
        if (served_empty()) {
            cout << "No patients in the served record.\n";
            return;
        }
        cout << "Served Patients (yet to be discharged):\n";
        for (const auto& pair : served_patients_record) {
            const Patient& p = pair.second;
            cout << "- ID: " << p.patient_id << ", Name: " << p.name
                 << " (priority " << p.priority << ", arrival #" << p.arrival << ")\n";
        }
    }
};

// Main function: Runs the user interface and handles user interactions.
int main() {
    PatientPriorityQueue pq;
    int choice;
    long long arrival_counter = 0;

    do {
        cout << "\n--- Hospital Patient Management System ---\n";
        cout << "1. Add Patient\n";
        cout << "2. Serve Next Patient\n";
        cout << "3. Update Patient Priority\n";
        cout << "4. Find Patient ID by Name\n";
        cout << "5. Display Waiting Queue\n";
        cout << "6. Remove Patient from Waiting Queue by ID\n";
        cout << "7. Display Served Patients\n";
        cout << "8. Discharge Served Patient by ID\n";
        cout << "9. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        if (!cin) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Please enter a number.\n";
            continue;
        }

        if (choice == 1) {
            string name;
            int priority;
            cout << "Enter patient name: ";
            cin >> name;
            cout << "Enter priority (1=low, 10=critical): ";
            cin >> priority;

            if (!cin || priority < 1 || priority > 10) {
                if(!cin) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                }
                cout << "Invalid priority. Must be between 1 and 10.\n";
                continue;
            }
            int new_id = pq.add(name, priority, arrival_counter++);
            cout << "Patient '" << name << "' added to the waiting queue with ID: " << new_id << "\n";
        }
        else if (choice == 2) {
            if (pq.waiting_empty()) {
                cout << "No patients in waiting queue.\n";
            } else {
                Patient p = pq.serve();
                cout << "Serving patient ID " << p.patient_id << " (" << p.name
                     << "). Record moved to served list.\n";
            }
        }
        else if (choice == 3) {
            if (pq.waiting_empty()) {
                cout << "Waiting queue is empty. No priorities to update.\n";
            } else {
                int id;
                cout << "Enter ID of patient to update: ";
                cin >> id;
                if (!cin) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); cout << "Invalid ID format.\n"; continue; }

                int new_priority;
                cout << "Enter new priority (1-10): ";
                cin >> new_priority;
                if (!cin || new_priority < 1 || new_priority > 10) {
                    if (!cin) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); }
                    cout << "Invalid priority. Must be between 1 and 10.\n";
                    continue;
                }

                if (pq.update_priority(id, new_priority)) {
                    cout << "Patient ID " << id << "'s priority has been updated to " << new_priority << ".\n";
                } else {
                    cout << "Patient ID " << id << " not found in the active waiting queue.\n";
                }
            }
        }
        else if (choice == 4) {
            string name;
            cout << "Enter name to search for: ";
            cin >> name;
            vector<int> ids = pq.find_ids_by_name(name);
            if (ids.empty()) {
                cout << "No patients found with the name '" << name << "'.\n";
            } else {
                cout << "Patient IDs found for '" << name << "': ";
                for (size_t i = 0; i < ids.size(); ++i) {
                    cout << ids[i] << (i == ids.size() - 1 ? "" : ", ");
                }
                cout << "\n";
            }
        }
        else if (choice == 5) {
            pq.display_waiting();
        }
        else if (choice == 6) {
            if (pq.waiting_empty()) {
                cout << "Waiting queue is empty.\n";
            } else {
                int id;
                cout << "Enter ID of patient to remove from waiting queue: ";
                cin >> id;
                if (!cin) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); cout << "Invalid ID format.\n"; continue; }
                if (pq.remove_from_waiting(id)) {
                    cout << "Patient with ID " << id << " removed from the waiting queue.\n";
                } else {
                    cout << "Patient ID " << id << " not found in the waiting queue.\n";
                }
            }
        }
        else if (choice == 7) {
            pq.display_served();
        }
        else if (choice == 8) {
            if (pq.served_empty()){
                cout << "Served patient list is empty.\n";
            } else {
                int id;
                cout << "Enter ID of served patient to discharge: ";
                cin >> id;
                if (!cin) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); cout << "Invalid ID format.\n"; continue; }
                if (pq.discharge_served(id)) {
                    cout << "Patient with ID " << id << " has been discharged.\n";
                } else {
                    cout << "Patient ID " << id << " not found in the served list.\n";
                }
            }
        }
        else if (choice != 9) {
            cout << "Invalid choice. Please enter a number between 1 and 9.\n";
        }
    } while (choice != 9);

    cout << "Exiting system.\n" << endl;
    return 0;
}