#include <iostream>
#include <sstream>
#include <fstream>
#include <vector>
#include <deque>
#include <map>
#include <regex>
#include <algorithm>
#include <cctype>
using namespace std;

//Custom enumeration for student status
//Contains following datatypes:
//- NotRequesting
//- Waiting
//- HelpOngoing
//- HelpComplete
//- Rejected
//- Given up
enum class StudentStatus {
	NotRequesting,
	Waiting,
	HelpOngoing,
	HelpComplete,
	Rejected,
	GivenUp
};
//Custom enumeration for demonstrator status
//Contains following datatypes:
//- NotArrived
//- Free
//- Helping
//- OnBreak
//- Left
enum class DemonstratorStatus {
	NotArrived,
	Free,
	Helping,
	OnBreak,
	Left
};

//Strcture holding information about one student
//Contains following data:
//- string requestTime
//- string studentId
//- string helpType
//- StudentStatus s_status
struct Students {
	string requestTime;
	int requestTimeMinutes;
	string studentId;
	string helpType;
	StudentStatus s_status;
};
//Strcture holding information about one demonstrator
//Contains following data:
//- string demonstratorName
//- DemonstratorStatus d_status
//- int helpingWhichStudent (value of -1 means no student is currently being helped by this demonstrator)
//- int helpFinishTime (value of -1 means no student is currently being helped by this demonstrator)
//- int helpNumber
struct Demonstrators {
	string demonstratorName;
	DemonstratorStatus d_status;
	int helpingWhichStudent; //Index of the student currently being helped by a given demonstrator (in the studentInfo vector)
	int helpFinishTime;
	int helpNumber = 0; //Amount of students a demonstrator has helped
};
//Structure holding information about a staff event
//Contains following data:
//- string name
//- string action
//- string eventTime
//- int eventTimeMinutes
struct DemonstratorEvent {
	string name;
	string action;
	string eventTime;
	int eventTimeMinutes;
};
//Structure holding information about the lab session
//Contains following data:
//- int labLengthTime
//- string labStartTime
//- map<string, int> maxSessionTime
//- int maxWaitTime
//- vector<int> waitTimes
struct Lab {
	int labLengthTime;
	string labStartTime;
	map<string, int> maxSessionTime = {{"quick", 0}, {"debug", 0}, {"sign-off", 0}}; //Maps every type of help to a maximum helping time
	int maxWaitTime = 0; //Maximum time a student will wait, before giving up
	vector<int> waitTimes; //Each value is how long a student had to wait for help
};

int TimeToMinutes(string timeToConvert);
string MinutesToTime(int timeToConvert);
bool ValidTimeFormat(string time);
bool ContainsOnlyNumbers(string stringToCheck);
bool ContainsOnlyLetters(string stringToCheck);
void UserInput(Lab &labInfo);
void InitializeDemonstratorInfo(vector<Demonstrators> &demonstratorInfo, vector<DemonstratorEvent> &demonstratorEvents);
void InitializeStudentInfo(vector<Students> &studentInfo);
void LabSimulation(vector<Students> &studentInfo, vector<Demonstrators> &demonstratorInfo, vector<DemonstratorEvent> &demonstratorEvents, Lab &labInfo);
void LabSummary(vector<Students> &studentInfo, vector<Demonstrators> &demonstratorInfo, Lab &labInfo);
void LogFileWrite(string stringToWrite);


int main() {
	vector<Students> studentInfo;
	vector<Demonstrators> demonstratorInfo;
	vector<DemonstratorEvent> demonstratorEvents;
	Lab labInfo;

	try { 
		UserInput(labInfo);
	}
	catch (const invalid_argument &exception) { 
		cerr << "Error! Invalid argument: " << exception.what() << endl;
		return -1;
	}

	try {
		InitializeStudentInfo(studentInfo);
		InitializeDemonstratorInfo(demonstratorInfo, demonstratorEvents);
	}
	catch (const runtime_error &expection) {
		cerr << "Error! A runtime error occured while initializing the data: " << expection.what() << endl;
		return -2;
	}

	try {
		LabSimulation(studentInfo, demonstratorInfo, demonstratorEvents, labInfo);
	}
	catch (const runtime_error &expection) {
		cerr << "Error! A runtime error occured while running the lab simulation: " << expection.what() << endl;
		return -3;
	}

	try {
		LabSummary(studentInfo, demonstratorInfo, labInfo);
	}
	catch (const runtime_error &expection) {
		cerr << "Error! A runtime error occured while outputting the lab summary: " << expection.what() << endl;
		return -4;
	}

	return 0;
}


//Converts time to raw minutes (for example 14:30 to 840 minutes -> 14 * 60 + 30)
//Returns the time in raw minutes
int TimeToMinutes(string timeToConvert) {
	int timeInMinutes = 0;
	int hoursInt;
	int minutesInt;
	string hoursString;
	string minutesString;
	stringstream ssTimeToConvert(timeToConvert);

	//Split the time into hours and minutes (14:30 - 14 hours and 30 minutes)
	getline(ssTimeToConvert, hoursString, ':');
	getline(ssTimeToConvert, minutesString);

	hoursInt = stoi(hoursString);
	minutesInt = stoi(minutesString);

	//Calculate the total amount of minutes
	timeInMinutes = (hoursInt * 60) + minutesInt;

	return timeInMinutes;
};

//Converts raw minutes into time again (for example 840 minutes to 14:30)
//Returns the raw minuts in time
string MinutesToTime(int timeToConvert) {
	string returnTime;
	int hours = timeToConvert / 60;
	int minutes = timeToConvert % 60;

	//Add extra 0 on the time from 0-9, so that the time appears as 09 and not 9 for instance
	if (minutes <= 9) {
		returnTime = to_string(hours) + ":0" + to_string(minutes);
	}
	if (hours <= 9) {
		returnTime = "0" + returnTime;
	}

	//Return the same time if no padding is needed
	if (hours > 9 && minutes > 9) {
		returnTime = to_string(hours) + ":" + to_string(minutes);
	}

	return returnTime;
}

//Uses regex to check that the time fits the 24 hour military time format HH:MM
//Returns true if the time follows the 24 hours military time format
bool ValidTimeFormat(string time) {
	bool isValid;
	regex timeFormat(R"(^([01][0-9]|2[0-3]):[0-5][0-9]$)"); //Define the HH:MM pattern (24 hours)
	isValid = regex_match(time, timeFormat); //Check if the pattern matches
	return isValid;
}

//Checks if a given string only contains integers from 0-9
//Returns true if the string is NOT empty and ONLY contains integers from 0-9
bool ContainsOnlyNumbers(string stringToCheck) {
	bool valid = true;

	if (stringToCheck.empty()) {
		valid = false;
	}

	//Checks if the string only contains integers from 0-9
	for (char c : stringToCheck) {
		if (c < '0' || c > '9') {
			valid = false;
			break;
		}
	}

	return valid;
}

//Checks if a string only contains letters with spaces
//Returns true if the latter is the case
bool ContainsOnlyLetters(string stringToCheck) {
	bool valid = false;
	if (stringToCheck.empty()) {
		return false;
	}

	for (char c : stringToCheck) {
		if (isalpha(c)) { //Check if the character is a letter (NOTE! isalpha returns false on spaces)
			valid = true;
		}
		else if (c != ' ') { //Check that the character is not a space
			return false;
		}
	}

	return valid;
}

//Asks user for input
//Throws an invalid_argument error, should the input not be valid
void UserInput(Lab &labInfo) {
	vector<string> requestLine = { 
		"How long should a help type of 'Quick' last (in minutes): ", 
		"How long should a help type of 'Debug' last (in minutes): ",
		"How long should a help type of 'Sign-off' last (in minutes): ",
	};
	vector<string> requestType = { "quick", "debug", "sign-off" };
	int sessionTimeBuffer;

	//Welcome screen
	cout << "Welcome to the ELEC362 - Lab Simulator! \n";
	cout << "The program first requires some information about the simulation! \n";
	cout << endl;

	//Loops through requestLine and gets user input 
	for (unsigned int i = 0; i < requestType.size(); i++) {
		cout << requestLine.at(i);

		//Check that the input is a positive integer
		if (!(cin >> sessionTimeBuffer) || (sessionTimeBuffer <= 0)) { 
			throw invalid_argument("Positive integer expected! \n");
		}

		labInfo.maxSessionTime.at(requestType.at(i)) = sessionTimeBuffer; //Update map
	}

	cout << "How long should a student wait for help, before giving up (in minutes): ";
	if (!(cin >> labInfo.maxWaitTime) || (labInfo.maxWaitTime <= 0)) { //Check that the input is a positive integer
		throw invalid_argument("Positive integer expected! \n");
	}

	cout << "When will the lab session start (in military time HH:MM): ";
	if (!(cin >> labInfo.labStartTime) || (ValidTimeFormat(labInfo.labStartTime) == false)) { //Check that the input follows the valid time format
		throw invalid_argument("Time format is invalid! \n");
	}

	cout << "How long will the lab session last (in minutes): ";
	if (!(cin >> labInfo.labLengthTime) || (labInfo.labLengthTime <= 0)) { //Check that the input is a positive integer
		throw invalid_argument("Positive integer expected! \n");
	}

	cout << endl;
	cout << "---- User Input Start ----\n";
	for (auto i : labInfo.maxSessionTime) {
		cout << i.first << " has a max session time of: " << i.second << " minutes \n";
	}
	cout << "Students will wait a maximum of: " << labInfo.maxWaitTime << " minutes, before giving up \n";
	cout << "The lab session will start at: " << labInfo.labStartTime << "\n";
	cout << "The lab session will last: " << labInfo.labLengthTime << " minutes \n";
	cout << "---- User Input End ---- \n";
	cout << "\n";
}

//Retrieves the student info from the .csv file
//Puts the retreievd info in a Students structure via pointers
void InitializeStudentInfo(vector<Students> &studentInfo) {
	string lineBuffer;
	string requestTimeBuffer;
	string studentIdBuffer;
	string helpTypeBuffer;
	unsigned int i = 0;

	//Open student info files
	ifstream studentInfoFile("Requests.csv");
	if (!studentInfoFile.is_open()) { throw runtime_error("Failed to open the Requests.csv file! \n"); }

	//Loop through the student data .csv file
	while (getline(studentInfoFile, lineBuffer)) { //Read one entire line
		//Do not include the first row of descriptions in the vectors		
		if (i != 0) {
			stringstream ssLineBuffer(lineBuffer); //Transfer the line into a stringstream -> Like accepting a new input/output stream

			//Extract the induvidual data from the stringstream
			getline(ssLineBuffer, requestTimeBuffer, ',');
			getline(ssLineBuffer, studentIdBuffer, ',');
			getline(ssLineBuffer, helpTypeBuffer); //The types of help are at the end, so no delimination needed -> Or else it will read both a typesOfHelp AND nextline requestTime

			//Check the time validity
			bool validTime = ValidTimeFormat(requestTimeBuffer);
			if (validTime == false) { 
				throw runtime_error("Invalid tiime data read from the Requests.csv file! \n"); 
			}
			//Check the read student id validity
			bool validId = ContainsOnlyNumbers(studentIdBuffer);
			if (validId == false) { 
				throw runtime_error("Invalid student id data read from the Requests.csv file! \n"); 
			}
			//Check the read help type validity
			for (char &c : helpTypeBuffer) { c = tolower(c); }
			bool validHelpType = helpTypeBuffer == "quick" || helpTypeBuffer == "debug" || helpTypeBuffer == "sign-off";
			if (validHelpType == false) { 
				throw runtime_error("Invalid help type data read from the Requests.csv file! \n"); 
			}

			//Make a new empty student structure in the vector
			studentInfo.emplace_back();
			//Initialize the values in the newly made student structure
			studentInfo.back().requestTime = (requestTimeBuffer);
			studentInfo.back().requestTimeMinutes = TimeToMinutes(requestTimeBuffer);
			studentInfo.back().studentId = (studentIdBuffer);
			studentInfo.back().helpType = (helpTypeBuffer);
			studentInfo.back().s_status = StudentStatus::NotRequesting;

		}
		i++;
	}


	cout << "---- Student Timeline Start ---- \n";
	for (unsigned int i = 0; i < studentInfo.size(); i++) {
		cout << studentInfo.at(i).requestTime << ", ";
		cout << studentInfo.at(i).studentId << ", ";
		cout << studentInfo.at(i).helpType << "\n";
	}
	cout << "---- Student Timeline End ---- \n";
	cout << "\n";
	studentInfoFile.close();
}

//Retrieves the demonstrator info from the .csv file
//Puts the retreievd info in a Demonstrators structure via pointers
void InitializeDemonstratorInfo(vector<Demonstrators> &demonstratorInfo, vector<DemonstratorEvent> &demonstratorEvents) {
	string lineBuffer;
	string actionTimeBuffer;
	string staffNameBuffer;
	string staffActionBuffer;
	unsigned int i = 0;

	//Open demonstrator info file
	ifstream staffInfoFile("Staff.csv");
	if (!staffInfoFile.is_open()) { throw runtime_error("Failed to open the Staff.csv file! \n"); }

	//Loop through the staff data .csv file
	while (getline(staffInfoFile, lineBuffer)) { //Read one entire line
		//Do not include the first row of descriptions in the vectors
		if (i != 0) {
			stringstream ssLineBuffer(lineBuffer); //Transfer the line into a stringstream -> Like accepting a new input/output stream

			//Extract the induvidual data from the stringstream
			getline(ssLineBuffer, actionTimeBuffer, ',');
			getline(ssLineBuffer, staffNameBuffer, ',');
			getline(ssLineBuffer, staffActionBuffer); //The types of help are at the end, so no delimination needed -> Or else it will read both a typesOfHelp AND nextline requestTime

			//Check if the demonstrator name only contains letters and spaces (in case surnames and middlenames)
			bool validName = ContainsOnlyLetters(staffNameBuffer);
			if (validName == false) {
				throw runtime_error("Invalid demonstrator name data read from the Requests.csv file! \n");
			}
			//Check that the time follows the valid format
			bool validTime = ValidTimeFormat(actionTimeBuffer);
			if (validTime == false) {
				throw runtime_error("Invalid time data read from the Requests.csv file! \n");
			}
			//Check if the demonstrator action is valid
			for (char &c : staffActionBuffer) { c = tolower(c); } //Lowercase the action type
			bool validAction = staffActionBuffer == "arrive" || staffActionBuffer == "break" || staffActionBuffer == "return" || staffActionBuffer == "leave";
			if (validAction == false) {
				throw runtime_error("Invalid event data read from the Requests.csv file! \n");
			}


			//Make a new empty demonstrator event structure in the vector
			demonstratorEvents.emplace_back();
			//Initialize the values in the newly made demonstrator event structure
			demonstratorEvents.back().name = staffNameBuffer;
			demonstratorEvents.back().action = staffActionBuffer;
			demonstratorEvents.back().eventTime = actionTimeBuffer;
			demonstratorEvents.back().eventTimeMinutes = TimeToMinutes(actionTimeBuffer);

			//Fill the demonstrator info vector with structures of each induvidual demonstrator, discarding duplicate demonstrators
			bool demonstratorAlreadyExist = false;
			for (const Demonstrators &demonstrator : demonstratorInfo) {
				if (demonstrator.demonstratorName == staffNameBuffer) {
					demonstratorAlreadyExist = true;
					break;
				}
			}
			//Initialize only new demonstrators
			if (demonstratorAlreadyExist == false) {
				demonstratorInfo.emplace_back();
				demonstratorInfo.back().demonstratorName = staffNameBuffer;
				demonstratorInfo.back().d_status = DemonstratorStatus::NotArrived;
				demonstratorInfo.back().helpFinishTime = 0;
				demonstratorInfo.back().helpingWhichStudent = -1;
			}
		}

		i++;
	}

	cout << "---- Demonstrator Timeline Start ---- \n";
	for (unsigned int i = 0; i < demonstratorEvents.size(); i++) {
		cout << demonstratorEvents.at(i).eventTime << ", ";
		cout << demonstratorEvents.at(i).name << ", ";
		cout << demonstratorEvents.at(i).action << endl;
	}
	cout << "---- Demonstrator Timeline End ---- \n";
	cout << endl;
	staffInfoFile.close();
}

//Simulates the entire lab session like a state machine.
//It will run a minute by minute simulation of the lab session, while following this general algorithm:
//- First, handle any demonstrator events (including students giving up due to demonstrators leaving or going on breaks)
//- Second, update student statuses
//- Third, check if any demonstrators are done with helping a student
//- Fourth, have a free demonstrator help a student requesting help
//Note! A student will give up their current session, should a demonstrator event of "break" or "leave" occur. Even if a student finishes their session as the demonstrator event happens.
//Note! Students who requests help or have an ongoing session when the lab session ends will also give up. Even if a student finishes their session as the lab ends.
//Note! Students who requests additional help, whilst already waiting for help or getting help, will have their request rejected. Even if their session finishes at the same time as the request.
void LabSimulation(vector<Students> &studentInfo, vector<Demonstrators> &demonstratorInfo, vector<DemonstratorEvent> &demonstratorEvents, Lab &labInfo) {
	int labStartTimeMinutes = TimeToMinutes(labInfo.labStartTime);;
	int labEndTimeMinutes = labStartTimeMinutes + labInfo.labLengthTime;
	int currentTimeMinutes = labStartTimeMinutes; 
	deque<string> studentQueue;

	cout << "---- Lab Simulation Start ---- \n";
	LogFileWrite("---- Lab Simulation Start ----");
	while (currentTimeMinutes < labEndTimeMinutes) {
		unsigned int infoIndex; //Points to a demonstrator index in demonstratorInfo
		unsigned int eventsIndex; //Points to a demonstrator index in demnstratorEvents

		//Handle demonstrator events
		for (eventsIndex = 0; eventsIndex < demonstratorEvents.size(); eventsIndex++) {
			if (demonstratorEvents.at(eventsIndex).eventTimeMinutes == currentTimeMinutes) { //Check if any event times should happen
				//Find the demonstratorInfo index correlating to the current demonstrator event
				bool demonstratorFound = false;
				for (infoIndex = 0; infoIndex < demonstratorInfo.size(); infoIndex++) {
					if (demonstratorInfo.at(infoIndex).demonstratorName == demonstratorEvents.at(eventsIndex).name) {
						demonstratorFound = true;
						break; //Breaking the for loop, so the infoIndex is preserved
					}
				} 
				if (demonstratorFound == false) { throw runtime_error("Demonstrator name not found!"); }

				//Check if any students sessions should be terminated early, due to the demonstrator going on break or leaving in the middle of the session
				if ((demonstratorEvents.at(eventsIndex).action == "break" || demonstratorEvents.at(eventsIndex).action == "leave")) {
					if (demonstratorInfo.at(infoIndex).d_status == DemonstratorStatus::Helping) {
						int studentIndex = demonstratorInfo.at(infoIndex).helpingWhichStudent;;
						string demonstratorName = demonstratorEvents.at(eventsIndex).name;
						studentInfo.at(studentIndex).s_status = StudentStatus::GivenUp;

						cout << "[" << MinutesToTime(currentTimeMinutes) << "]: " << studentInfo.at(studentIndex).studentId
							 << " has given up, due to the demonstrator going on break or leaving in the middle of the session!" << endl;
					}
				}

				//Check what type of event it is and update demonstrators accordingly
				if (demonstratorEvents.at(eventsIndex).action == "arrive") {
					if (demonstratorInfo.at(infoIndex).d_status != DemonstratorStatus::NotArrived) {
						throw runtime_error("Demonstrator attempted to arrive while not being present!");
					}
					demonstratorInfo.at(infoIndex).d_status = DemonstratorStatus::Free;
					demonstratorInfo.at(infoIndex).helpFinishTime = -1;
					demonstratorInfo.at(infoIndex).helpingWhichStudent = -1;
					//cout << "[" << demonstratorEvents.at(eventsIndex).eventTime << "]: "
						 //<< demonstratorInfo.at(infoIndex).demonstratorName << " arrived!"  << endl;
				}
				if (demonstratorEvents.at(eventsIndex).action == "break") {
					if (demonstratorInfo.at(infoIndex).d_status != DemonstratorStatus::Free && demonstratorInfo.at(infoIndex).d_status != DemonstratorStatus::Helping) {
						throw runtime_error("Demonstrator attempted to take an invalid break!");
					}
					demonstratorInfo.at(infoIndex).d_status = DemonstratorStatus::OnBreak;
					demonstratorInfo.at(infoIndex).helpFinishTime = -1;
					demonstratorInfo.at(infoIndex).helpingWhichStudent = -1;
					//cout << "[" << demonstratorEvents.at(eventsIndex).eventTime << "]: "
						 //<< demonstratorInfo.at(infoIndex).demonstratorName << " went on break!" << endl;
				}
				if (demonstratorEvents.at(eventsIndex).action == "return") {
					if (demonstratorInfo.at(infoIndex).d_status != DemonstratorStatus::OnBreak) {
						throw runtime_error("Demonstrator attempted to return from a state other than OnBreak!");
					}
					demonstratorInfo.at(infoIndex).d_status = DemonstratorStatus::Free;
					demonstratorInfo.at(infoIndex).helpFinishTime = -1;
					demonstratorInfo.at(infoIndex).helpingWhichStudent = -1;
					//cout << "[" << demonstratorEvents.at(eventsIndex).eventTime << "]: "
						 //<< demonstratorInfo.at(infoIndex).demonstratorName << " returned from their break!" << endl;
				}
				if (demonstratorEvents.at(eventsIndex).action == "leave") {
					if (demonstratorInfo.at(infoIndex).d_status == DemonstratorStatus::NotArrived || demonstratorInfo.at(infoIndex).d_status == DemonstratorStatus::Left) {
						throw runtime_error("Demonstrator attempted to leave at an invalid state!");
					}
					demonstratorInfo.at(infoIndex).d_status = DemonstratorStatus::Left;
					demonstratorInfo.at(infoIndex).helpFinishTime = -1;
					demonstratorInfo.at(infoIndex).helpingWhichStudent = -1;
					//cout << "[" << demonstratorEvents.at(eventsIndex).eventTime << "]: "
						 //<< demonstratorInfo.at(infoIndex).demonstratorName << " left the lab session!" << endl;
				}
			}
		}
		

		//Update the student statuses
		for (unsigned int i = 0; i < studentInfo.size(); i++) {
			if (studentInfo.at(i).requestTimeMinutes == currentTimeMinutes && studentInfo.at(i).s_status == StudentStatus::NotRequesting) {
				bool validDuplicateFound = false;

				//Rejects students trying to simultaneously request help multiple times, who still waiting for help or are being helped
				for (unsigned int i2 = 0; i2 < studentInfo.size(); i2++) { //Loop through the studentInfo again, in an attempt to find duplicate students
					if (studentInfo.at(i).studentId == studentInfo.at(i2).studentId) {
						if (studentInfo.at(i2).s_status == StudentStatus::Waiting || studentInfo.at(i2).s_status == StudentStatus::HelpOngoing) {
							validDuplicateFound = true;
							studentInfo.at(i).s_status = StudentStatus::Rejected;
							//cout << "[" << studentInfo.at(i).requestTime << "]: " << studentInfo.at(i).studentId
								//<< " was rejected from getting help, as they are either already waiting for help, or are already being helped!" << endl;
							break;
						}
					}
				}
				//Check if any students are asking for help after the duplication check
				if (validDuplicateFound == false) {
					studentInfo.at(i).s_status = StudentStatus::Waiting;
					studentQueue.push_back(studentInfo.at(i).studentId); //Add student in queue
					//cout << "[" << studentInfo.at(i).requestTime << "]: " << studentInfo.at(i).studentId
						//<< " is waiting for help!" << endl;
				}
			}

			//Check if any students are giving up (reached their max waiting time limit)
			int waitTime = currentTimeMinutes - studentInfo.at(i).requestTimeMinutes;
			if (waitTime > labInfo.maxWaitTime && studentInfo.at(i).s_status == StudentStatus::Waiting) {
				studentInfo.at(i).s_status = StudentStatus::GivenUp;

				//Find and remove the student's index in the queue
				auto studentIndexIter = find(studentQueue.begin(), studentQueue.end(), studentInfo.at(i).studentId);
				if (studentIndexIter != studentQueue.end()) { //Ensure we're not trying to remove a student who doesn't exist
					studentQueue.erase(studentIndexIter); //Remove the student from the queue, as they have given up and left
				}

				//cout << "[" << MinutesToTime(currentTimeMinutes) << "]: " << studentInfo.at(i).studentId 
					 //<< " has given up due to the waiting time limit!" << endl;
			}
		}
			//Free any students who are done with their help session (reached maximum help time allowed)
			for (unsigned int i = 0; i < demonstratorInfo.size(); i++) {
				if (demonstratorInfo.at(i).helpFinishTime == currentTimeMinutes && demonstratorInfo.at(i).d_status == DemonstratorStatus::Helping) {
					int studentIndex = demonstratorInfo.at(i).helpingWhichStudent;
					studentInfo.at(studentIndex).s_status = StudentStatus::HelpComplete;
					//cout << "[" << MinutesToTime(currentTimeMinutes) << "]: " << studentInfo.at(studentIndex).studentId 
						//<< " has finished their session with " << demonstratorInfo.at(i).demonstratorName << endl;
				}
			}


		//Check if any demonstrators should be done with a helping session too
		for (unsigned int i = 0; i < demonstratorInfo.size(); i++) {
			if (demonstratorInfo.at(i).helpFinishTime == currentTimeMinutes && demonstratorInfo.at(i).d_status == DemonstratorStatus::Helping) {
				//Update demomstrator info -> Free them
				demonstratorInfo.at(i).helpFinishTime = 0;
				demonstratorInfo.at(i).helpingWhichStudent = -1;
				demonstratorInfo.at(i).d_status = DemonstratorStatus::Free;
				//cout << "[" << MinutesToTime(currentTimeMinutes) << "]: " << demonstratorInfo.at(i).demonstratorName
					 //<< " has finished helping a student, and is now free! \n";
			}
		}


		//Have a free demonstrator help a waiting student
		for (unsigned int i = 0; i < demonstratorInfo.size(); i++) {
			//Skips a demonstrator who's not free
			if (demonstratorInfo.at(i).d_status != DemonstratorStatus::Free) { continue; }

			//Standard algorithm -> First student in queue gets priority
			if ((labStartTimeMinutes + labInfo.labLengthTime) - currentTimeMinutes > 15 && studentQueue.empty() == false) {
				int infoIndex;
				bool studentFound = false;

				//Find index of the student (first in deque) in the studentInfo vector
				for (infoIndex = 0; infoIndex < studentInfo.size(); infoIndex++) {
					if (studentQueue.front() == studentInfo.at(infoIndex).studentId && studentInfo.at(infoIndex).s_status == StudentStatus::Waiting) {
						studentFound = true;
						break; //Break the loop to perserve the studentIndex
					}
				}
				if (studentFound == false) { throw runtime_error("Student ID not found!"); }

				//Make a demonstrator help the next student in queue
				if (demonstratorInfo.at(i).d_status == DemonstratorStatus::Free) {
					//Update demonstrator status to helping a student 
					demonstratorInfo.at(i).d_status = DemonstratorStatus::Helping;
					demonstratorInfo.at(i).helpFinishTime = currentTimeMinutes + labInfo.maxSessionTime[studentInfo.at(infoIndex).helpType];
					demonstratorInfo.at(i).helpingWhichStudent = infoIndex; //A demonstrator helps the student who's first in the queue
					demonstratorInfo.at(i).helpNumber++;

					//Update student statuses accordingly
					studentInfo.at(infoIndex).s_status = StudentStatus::HelpOngoing;
					studentQueue.pop_front(); //Remove the stuudent from the queue, as they are current getting help and is no longer a part of the queue for waiting
					
					//Add the wait time for the student to the vector
					int waitingTime = currentTimeMinutes - studentInfo.at(infoIndex).requestTimeMinutes;
					labInfo.waitTimes.push_back(waitingTime);

					//Output to terminal
					cout << "[" << MinutesToTime(currentTimeMinutes) << "]: " << studentInfo.at(infoIndex).studentId << " is now being helped by "
						<< demonstratorInfo.at(i).demonstratorName << " with " << studentInfo.at(infoIndex).helpType << endl;
					//Output to logfile
					string helpLogString = "[" + MinutesToTime(currentTimeMinutes) + "]: " + studentInfo.at(infoIndex).studentId + " is now being helped by " +
						demonstratorInfo.at(i).demonstratorName + " with " + studentInfo.at(infoIndex).helpType;
					LogFileWrite(helpLogString);
				}
			}

			//Modified algorithm -> First student with "sign-off" help type gets priority in the last 15 minutes
			else if (studentQueue.empty() == false) {
				int infoIndex; //Where in the studentInfo vector the student with the sign-off request is located
				int queueIndex; //Where in the queue the student with the sign-off request is located
				bool studentFound = false;

				//Find index of the student (first in queue with sign-off" help type) in the studentInfo vector
				for (queueIndex = 0; queueIndex < studentQueue.size(); queueIndex++) {
					for (infoIndex = 0; infoIndex < studentInfo.size(); infoIndex++) {
						if (studentQueue.at(queueIndex) == studentInfo.at(infoIndex).studentId && studentInfo.at(infoIndex).helpType == "sign-off" && studentInfo.at(infoIndex).s_status == StudentStatus::Waiting) {
							studentFound = true;
							break; //Break the loop to perserve the infoIndex and queueIndex of the first sign-off request
						}
					}
					//Makes sure to break the outer loop too
					if (studentFound == true) { break; }
				}
				//No sign-off requests found makes the program return back to the standard algorithm 
				//Find index of the student (first in deque) in the studentInfo vector 
				if (studentFound == false) {
					queueIndex = 0; //Fall back to the first student in the queue again

					for (infoIndex = 0; infoIndex < studentInfo.size(); infoIndex++) {
						if (studentQueue.front() == studentInfo.at(infoIndex).studentId && studentInfo.at(infoIndex).s_status == StudentStatus::Waiting) {
							studentFound = true;
							break; //Break the loop to perserve the studentIndex
						}
					}
				}
				if (studentFound == false) { throw runtime_error("Student ID not found!"); }

				//Make a demonstrator help the found student
				if (demonstratorInfo.at(i).d_status == DemonstratorStatus::Free) {
					//Update demonstrator status to helping a student 
					demonstratorInfo.at(i).d_status = DemonstratorStatus::Helping;
					demonstratorInfo.at(i).helpFinishTime = currentTimeMinutes + labInfo.maxSessionTime[studentInfo.at(infoIndex).helpType];
					demonstratorInfo.at(i).helpingWhichStudent = infoIndex; //A demonstrator helps the student who's been waiting the longest
					demonstratorInfo.at(i).helpNumber++;

					//Update student statuses accordingly
					studentInfo.at(infoIndex).s_status = StudentStatus::HelpOngoing;
					studentQueue.erase(studentQueue.begin() + queueIndex); //Remove the stuudent from the queue, as they are current getting help and is no longer a part of the queue for waiting
					
					//Add the wait time for the student to the vector
					int waitingTime = currentTimeMinutes - studentInfo.at(infoIndex).requestTimeMinutes;
					labInfo.waitTimes.push_back(waitingTime);

					//Output to terminal
					cout << "[" << MinutesToTime(currentTimeMinutes) << "]: " << studentInfo.at(infoIndex).studentId << " is now being helped by "
						 << demonstratorInfo.at(i).demonstratorName << " with " << studentInfo.at(infoIndex).helpType << endl;
					//Output to logfile
					string helpLogString = "[" + MinutesToTime(currentTimeMinutes) + "]: " + studentInfo.at(infoIndex).studentId + " is now being helped by " +
						                   demonstratorInfo.at(i).demonstratorName + " with " + studentInfo.at(infoIndex).helpType;
					LogFileWrite(helpLogString);
				}
			}
		}

		//Increase the current time by one minute
		currentTimeMinutes++;
	}

	//Any students still being helped when the lab session ends, will have their session terminated and give up
	int studentIndex;
	for (unsigned int i = 0; i < demonstratorInfo.size(); i++) {
		//Find and terminate any ongoing session
		if (demonstratorInfo.at(i).d_status == DemonstratorStatus::Helping) {
			//Make the student give up their current session
			studentIndex = demonstratorInfo.at(i).helpingWhichStudent;
			studentInfo.at(studentIndex).s_status = StudentStatus::GivenUp;
			cout << "[" << MinutesToTime(currentTimeMinutes) << "]: "
				<< studentInfo.at(studentIndex).studentId << " gave up, due to the lab session ending!" << endl;

			//Assume that the demonstrator also leaves
			demonstratorInfo.at(i).helpFinishTime = -1;
			demonstratorInfo.at(i).helpingWhichStudent = -1;
			demonstratorInfo.at(i).d_status = DemonstratorStatus::Left;
			//cout << "[" << MinutesToTime(currentTimeMinutes) << "]: "
				//<< demonstratorInfo.at(i).demonstratorName << " left the lab session, due to the lab session ending!" << endl;
		}

		//Make sure that other demonstrators also leaves as the lab ends
		if (demonstratorInfo.at(i).d_status != DemonstratorStatus::Left) {
			demonstratorInfo.at(i).helpFinishTime = -1;
			demonstratorInfo.at(i).helpingWhichStudent = -1;
			demonstratorInfo.at(i).d_status = DemonstratorStatus::Left;
			//cout << "[" << MinutesToTime(currentTimeMinutes) << "]: "
				//<< demonstratorInfo.at(i).demonstratorName << " left the lab session, due to the lab session ending!" << endl;
		}
	}
	//Any student also currently waiting in the queue also gives up
	int infoIndex;
	string studentId;
	while (studentQueue.empty() == false) {
		studentId = studentQueue.front();
		studentQueue.pop_front();

		//Find the student index in the studentInfo vector and update the student status
		for (infoIndex = 0; infoIndex < studentInfo.size(); infoIndex++) {
			if (studentId == studentInfo.at(infoIndex).studentId && studentInfo.at(infoIndex).s_status == StudentStatus::Waiting) {
				studentInfo.at(infoIndex).s_status = StudentStatus::GivenUp;
				//cout << "[" << MinutesToTime(currentTimeMinutes) << "]: "
					 //<< studentInfo.at(infoIndex).studentId << " gave up, due to the lab session ending!" << endl;
			}
		}
	}

	cout << "---- Lab Simulation End ---- \n";
	LogFileWrite("---- Lab Simulation End ---- \n");
}

//Prints out the lab summary
void LabSummary(vector<Students> &studentInfo, vector<Demonstrators> &demonstratorInfo, Lab &labInfo) {
	int studentsGivenUp = 0;
	double averageWait = 0;

	//Calculate the average wait
	double totalWaitTime = 0;
	double numberOfStudents = 0;
	for (unsigned int i = 0; i < labInfo.waitTimes.size(); i++) {
		totalWaitTime = totalWaitTime + labInfo.waitTimes.at(i);
		numberOfStudents++;
	}
	if (numberOfStudents != 0) { averageWait = totalWaitTime / numberOfStudents;  }
	else { averageWait = 0; }

	//Count the amount of students who gave up
	for (unsigned int i = 0; i < studentInfo.size(); i++) {
		if (studentInfo.at(i).s_status == StudentStatus::GivenUp) {
			studentsGivenUp++;
		}
	}

	//Output to terminal
	cout << endl;
	cout << "---- Lab Summary Begin ---- \n"; 
	cout << "Average wait time: " << averageWait << " minute(s)" << endl; 
	cout << "Number of student(s) who gave up: " << studentsGivenUp << endl;
	cout << "Demonstrator utilization: \n";

	//Output to logfile
	string averageWaitString = "Average wait time: " + to_string(averageWait) + " minute(s)";
	string gaveUpString = "Number of student(s) who gave up: " + to_string(studentsGivenUp);
	LogFileWrite("---- Lab Summary Begin ----");
	LogFileWrite(averageWaitString);
	LogFileWrite(gaveUpString);
	LogFileWrite("Demonstrator utilization: ");

	for (unsigned int i = 0; i < demonstratorInfo.size(); i++) {
		//Output to terminal
		cout << demonstratorInfo.at(i).demonstratorName << " helped " << demonstratorInfo.at(i).helpNumber << " student(s) in total \n";
		//Output to logfile
		string utilizationString = demonstratorInfo.at(i).demonstratorName + " helped " + to_string(demonstratorInfo.at(i).helpNumber) + " student(s) in total";
		LogFileWrite(utilizationString);
	}

	cout << "---- Lab Summary End ---- \n";
	LogFileWrite("---- Lab Summary End ----");

	cout << endl;
	cout << "An additional shortened log file has also been created with name LabSimulationLog.txt!" << endl;
}

//Writes the output to a log .txt file
int i = 0;
void LogFileWrite(string stringToWrite) {
	ofstream logFile("LogSimulationLog.txt", ios::app); //Make sure not to delete previous log

	if (i == 0) {
		//Adds two spaces between multiple session logs
		logFile << endl;
		logFile << endl;
	}

	if (logFile.is_open() == false) {
		throw runtime_error("Could not open the log file!");
	}

	logFile << stringToWrite << endl;
	logFile.close();
	i++;
}
