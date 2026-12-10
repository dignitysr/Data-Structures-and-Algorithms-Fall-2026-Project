#pragma once
#include "ArrayStack.h"
#include "Car.h"
#include "UI.h"
#include "priQueue.h"
#include "Node.h"
#include"WashBay.h"
#include"ElecBay.h"
#include"MechBay.h"
#include"DiagBay.h"
#include"WAIT_MU.h"
#include"WAIT_WU.h"
#include"WAIT_EU.h"
#include"LATE_List.h"
#include"IDLE_List.h"
#include"ERLY_List.h"
#include"Statistics.h"
#include "DEFS.h"
#include <fstream>
#include <iomanip>

class Center
{
	float Pcancel;
	float Presc;

	int onTimeCount = 0;
	Statistics centerStatistics;
	PriorityQueue<Car*> serviceCars;
	ArrayStack<Car*> finishedCars;
	ArrayStack<Car*> cancelledCars;
	LinkedQueue<WashBay*> freeWUList;
	LinkedQueue<ElecBay*> freeEUList;
	LinkedQueue<MechBay*> freeMUList;
	LinkedQueue<DiagBay*> freeDUList;

	WaitWU washWaitingList;
	WaitMU mechWaitingList;
	WaitEU elecWaitingList;
	WaitWU vipwashWaitingList;
	WaitMU vipmechWaitingList;
	WaitEU vipelecWaitingList;

	PriorityQueue<Car*> diagCars;
	LinkedQueue<Car*>  readyList;
	LATEList lateList;
	ERLYList earlyList;
	IDLEList idleList;
	LinkedQueue<Car*>  vipReadyList;
	LATEList vipLateList;
	ERLYList vipEarlyList;
	IDLEList vipIdleList;

public:
	void loadFile(string filename);
	void saveStatistics(string fileName);
	Statistics& getStatistics();

	void finishCar(Car* car, int currentTimestep);
	void cancelCar(Car* car, int currentTimestep);
	void rescheduleCar(Car* car, int currentTimestep);

	bool assignToWash(Car* car, int currentTimestep);
	bool assignToMech(Car* car, int currentTimestep);
	bool assignToElec(Car* car, int currentTimestep);
	bool assignToRandomBay(Car* car, int currentTimestep);
	
	int distributeIdleCars(int currentTimestep);
	int vipdistributeIdleCars(int currentTimestep);
	void diagnoseCars(int currentTimestep);
	void handleEarlyCars(int currentTimestep, int distributedCars);
	void viphandleEarlyCars(int currentTimestep, int distributedCars);
	void handleLateCars(int currentTimestep);
	void viphandleLateCars(int currentTimestep);
	// i hate me
	void handleDiagnosis(int currentTimestep);
    bool handleNextService(Car* car, int currentTimestep);

	Car* handleCarAfterDiag(Car* car, int currentTimestep);
	void returnBayToFreeList(Bay* bay);

	bool readyToDiag(int currentTimestep); //Transfers a car from ready list to a diagnosis bay
	bool vipreadyToDiag(int currentTimestep); //Transfers a car from ready list to a diagnosis bay

	//Assigns a car from the waiting list of a bay to its corresponding bay
	bool assignMechServiceCar(int currentTimestep); 
	bool vipassignMechServiceCar(int currentTimestep); 
	bool assignElecServiceCar(int currentTimestep);
	bool vipassignElecServiceCar(int currentTimestep);
	bool assignWashServiceCar(int currentTimestep);
	bool vipassignWashServiceCar(int currentTimestep);


	void assignService(int currentTimestep); //dequeues all service waiting lists in one timestep


	void toFinishList(Car* car, int currentTimestep); //Pushes a car into the finished list
	bool checkService(int currentTimestep); //Checks if a car has finished a service or not

	bool runTestSimulation(int currentTimestep);
	bool runSimulation(int currentTimestep);
	bool endSimulation();
	void allocateBays(int count);
	void allocateNewBays(Bay* bay, int number, int cap = 1);
	void printAll(UI* X);
	void generateIdles();
};