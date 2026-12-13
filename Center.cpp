#include "Center.h"

static ServiceType getTypeFromBayPointer(Bay* bay);

void Center::loadFile(string filename) {
	int N_DU, N_MU, N_EU, N_WU, WB_Cap, M, VT, CID, PT, DD;
	ifstream InFile(filename);
	if (InFile.is_open()) {
		InFile >> N_DU;
		DiagBay DB;
		centerStatistics.addTotalBayCount(&DB, N_DU);
		allocateNewBays(&DB, N_DU);
		InFile >> N_MU;
		MechBay MB;
		centerStatistics.addTotalBayCount(&MB, N_MU);
		allocateNewBays(&MB, N_MU);
		InFile >> N_EU;
		ElecBay EB;
		centerStatistics.addTotalBayCount(&EB, N_EU);
		allocateNewBays(&EB, N_EU);	
		InFile >> N_WU;
		InFile >> WB_Cap;
		WashBay WB(WB_Cap);
		centerStatistics.addTotalBayCount(&WB, N_WU);
		allocateNewBays(&WB, N_WU, WB_Cap);	
		InFile >> Pcancel;
		InFile >> Presc;
		InFile >> M;
		centerStatistics.setTotalCars(M);
		for (int i = 0;i < M;i++)
		{
			InFile >> VT;
			InFile >> CID;
			InFile >> PT;
			InFile >> DD;
			Car* dummy = new Car(CID, PT, VT, DD);
			idleList.enqueue(dummy);
			
		}
	}
}

void Center::saveStatistics(string fileName)
{
	ofstream outFile(fileName+".txt");
	if (outFile.is_open()) {
		outFile << left;
		outFile << setw(10) << "FT" << setw(10) << "CID" << setw(10) << "PT" << setw(10) << "VT" << setw(10) << "TW" << setw(10) << "TS" << setw(10) << "State";
		outFile << endl;
		Car* car1, *car2;
		while (finishedCars.peek(car1) && cancelledCars.peek(car2)) {
			if (car1->getFT() >= car2->getFT()) {
				finishedCars.pop(car1);
				outFile << setw(10) << car1->getFT() << setw(10) << car1->getID() << setw(10) << car1->getPT() << setw(10) << car1->getVT() << setw(10) << car1->getTotalWaitingTime() << setw(10) << car1->getTotalServiceTime() << setw(10) << "F" << endl;
			}
			else {
				cancelledCars.pop(car2);
				outFile << setw(10) << car2->getFT() << setw(10) << car2->getID() << setw(10) << car2->getPT() << setw(10) << car2->getVT() << setw(10) << car2->getTotalWaitingTime() << setw(10) << car2->getTotalServiceTime() << setw(10) << "C" << endl;
			}
		}
		while (finishedCars.pop(car1)) {
			outFile << setw(10) << car1->getFT() << setw(10) << car1->getID() << setw(10) << car1->getPT() << setw(10) << car1->getVT() << setw(10) << car1->getTotalWaitingTime() << setw(10) << car1->getTotalServiceTime() << setw(10) << "F" << endl;
			
		}
		while (cancelledCars.pop(car2)) {
			outFile << setw(10) << car2->getFT() << setw(10) << car2->getID() << setw(10) << car2->getPT() << setw(10) << car2->getVT() << setw(10) << car2->getTotalWaitingTime() << setw(10) << car2->getTotalServiceTime() << setw(10) << "C" << endl;

		}
		int MBCount = centerStatistics.getMBCount();
		int DBCount = centerStatistics.getDBCount();
		int EBCount = centerStatistics.getEBCount();
		int WBCount = centerStatistics.getWBCount();
		float avgWaitingTime = float(float(centerStatistics.getTotalWaitingTime()) / centerStatistics.getTotalCars());
		float avgServiceTime = float(float(centerStatistics.getTotalServiceTime()) / centerStatistics.getTotalCars());
		int totalTimeStep = centerStatistics.getTotalSimulationTime();
		int totalCars = centerStatistics.getTotalCars();
		float avgWaitToServiceRatio = avgWaitingTime / avgServiceTime;
		float MBUti = float(float(centerStatistics.getMBUtilization()) / (totalTimeStep*MBCount))*100.0F;
		float WBUti = float(float(centerStatistics.getWBUtilization()) / (totalTimeStep*WBCount))*100.0F;
		float EBUti = float(float(centerStatistics.getEBUtilization()) / (totalTimeStep*EBCount))*100.0F;
		float DBUti = float(float(centerStatistics.getDBUtilization()) / (totalTimeStep*DBCount))*100.0F;
		float cancelRate = float(float(centerStatistics.getCancellationCount()) / totalCars) * 100.0F;
		float rescheduleRate = float(float(centerStatistics.getReschedulingCount()) / totalCars) * 100.0F;
		int FSAvgWT = centerStatistics.getFSTotalWaitingTime() / centerStatistics.getFScount();
		int SSAvgWT= centerStatistics.getSSTotalWaitingTime() / centerStatistics.getSScount();
		float latencyReduction = float(float(SSAvgWT - FSAvgWT) / SSAvgWT) * 100.0F;

		outFile << "------------------------Statistics---------------------------------------" << endl;
		outFile << "Total Simulation Time = " << totalTimeStep<< "|Total Cars = " << totalCars << endl;
		outFile << "Avg Waiting Time(TW) = " <<avgWaitingTime << " timesteps | Avg Service Time(TS) = " << avgServiceTime << " timesteps" << endl;
		outFile << "Average Wait - to - Service Ratio : " << avgWaitToServiceRatio << "%" << endl;
		outFile << "Bay Utilization : MB = " << MBUti << "%, WB = " << WBUti << "%, EB = " << EBUti << "%, DB = " << DBUti << "% " << endl;
		outFile << "Cancellation Rate = " << cancelRate << "% | Rescheduling Rate = " << rescheduleRate << "% " << endl;
		outFile << "Flexible Sequence(FS) Average WT : " << FSAvgWT << " timesteps" << endl;
		outFile << "Strict Sequence(SS) Average WT : " << SSAvgWT << " timesteps" << endl;
		outFile << latencyReduction << "% latency reduction via FS" << endl;
		outFile.close();

	}

}

Statistics& Center::getStatistics()
{
	return centerStatistics;
}

void Center::handleDiagnosis(int currentTimestep)
{
	Car* finishedCars;
	int finishedTime;

	// check finished diagnosis
	while (diagCars.peek(finishedCars, finishedTime) && finishedTime==-currentTimestep) {
		bool canncelled = false;
		diagCars.dequeue(finishedCars, finishedTime);
		DiagBay* diagBay = (DiagBay*)finishedCars->getBay();
		freeDUList.enqueue(diagBay);
		finishedCars->setBay(nullptr);
		finishedCars->generateRandomservices();  // generate random set of services
		
		if (Car* cancelledCar = handleCarAfterDiag(finishedCars, currentTimestep))
		{
			canncelled = true;  // if cancelled doesn't add totalservicetime 
			
		}
		if (!canncelled){
			finishedCars->setTotalServicetime();
			centerStatistics.addTotalServiceTime(finishedCars->getTotalServiceTime());
			
			handleNextService(finishedCars,-finishedTime);
		}
	}
}

bool Center::handleNextService(Car* car,int currentTimestep) {
		if (!car) return false;

		if (car->getBay()) {
			Bay* bay = car->getBay();
			returnBayToFreeList(bay);
			bay->decrementCount();
			car->setBay(nullptr);
		}

		if (car->getSrvList().isEmpty()) {
			return false;
		}

		car->setStatus(STATUS_WAIT);
		Service* choosenService;
	
		if (car->getSeqType() == FS) {
			car->getSrvList().makeitflixable(elecWaitingList,mechWaitingList,washWaitingList);
        // if flixable rearrange sevices first
		}
		car->getSrvList().peek(choosenService);

		switch (choosenService->getServiceType()) {

		case  TYPE_MU: {
			if (car->getrank() == NORMAL)
				mechWaitingList.enqueue(car);
			else
				vipmechWaitingList.enqueue(car);
			break;
		}
		case  TYPE_EU: {
			if (car->getrank() == NORMAL)
				elecWaitingList.enqueue(car);
			else
				vipelecWaitingList.enqueue(car);
			break;
		}
		default: {
			if (car->getrank() == NORMAL)
				washWaitingList.enqueue(car);
			else
				vipwashWaitingList.enqueue(car);
			break;
		}
		}
		 //sets the timestep when the car entered the waitinglist
		car->setInitialTimestep(currentTimestep);
		return true;
}

void Center::returnBayToFreeList(Bay* bay) {
	switch (getTypeFromBayPointer(bay)) {
		case TYPE_MU:
			freeMUList.enqueue((MechBay*)bay);
			break;
		case TYPE_WU:
			if (bay->getCarCount() == bay->getCapacity()) freeWUList.enqueue((WashBay*)bay);
			break;
		case TYPE_EU:
			freeEUList.enqueue((ElecBay*)bay);
			break;
		}
}

bool Center::readyToDiag(int currentTimestep)
{
	//Checks if no car is in ready list or if no free diagnosis bays are available
	while (!(readyList.isEmpty() || freeDUList.isEmpty())) {
		Car* car = nullptr;
		readyList.dequeue(car);
		DiagBay* bay;
		freeDUList.dequeue(bay); //dequeues a free diagnosis bay
		car->setBay(bay); //sets bay to that car
		centerStatistics.addBayUtilization(bay,nullptr, car);//records the timestep utilization of the type of this bay
		int time=car->addTotalWaitingTime(currentTimestep); //adds the waiting time between ready and diag
		centerStatistics.addTotalWaitingTime(car, time); 
		car->setStatus(STATUS_DIAG); //changes car status
		diagCars.enqueue(car, -(currentTimestep+car->getDD())); //Enqueues the car into the cars being diagnosed list according to how much time it will take
	}
	return true;
}

bool Center::vipreadyToDiag(int currentTimestep)
{
	while (!(vipReadyList.isEmpty() || freeDUList.isEmpty())) {
		Car* car = nullptr;
		vipReadyList.dequeue(car);
		DiagBay* bay;
		freeDUList.dequeue(bay); //dequeues a free diagnosis bay
		car->setBay(bay); //sets bay to that car
		centerStatistics.addBayUtilization(bay, nullptr, car);//records the timestep utilization of the type of this bay
		int time = car->addTotalWaitingTime(currentTimestep); //adds the waiting time between ready and diag
		centerStatistics.addTotalWaitingTime(car, time);
		car->setStatus(STATUS_DIAG); //changes car status
		diagCars.enqueue(car, -(currentTimestep + car->getDD())); //Enqueues the car into the cars being diagnosed list according to how much time it will take
	}
	return true;
}

bool Center::assignMechServiceCar(int currentTimestep)
{
	//Checks if no free Mechanical bays are available 
	while (!(mechWaitingList.isEmpty() || freeMUList.isEmpty())) {
		Car* temp = nullptr;
		mechWaitingList.dequeue(temp);
		MechBay* bay;
		Service* ser;
		temp->getSrvList().dequeue(ser); //Removes the service from the car's service list
		freeMUList.dequeue(bay); //Removes the bay from free bay list
		bay->incrementCount();
		temp->setBay(bay);//sets bay to that car
		temp->setStatus(STATUS_SERV); //Changes car Status
		centerStatistics.addBayUtilization(bay, ser, temp);//records the timestep utilization of the type of this bay
		int time = temp->addTotalWaitingTime(currentTimestep);
		centerStatistics.addTotalWaitingTime(temp, time);
	
		serviceCars.enqueue(temp, -(currentTimestep + ser->getDuration())); //Enqueues the car into cars in service based on its completion time
	}

	return true;
}

bool Center::vipassignMechServiceCar(int currentTimestep)
{
	while (!(vipmechWaitingList.isEmpty() || freeMUList.isEmpty())) {
		Car* temp = nullptr;
		vipmechWaitingList.dequeue(temp);
		MechBay* bay;
		Service* ser;
		temp->getSrvList().dequeue(ser); //Removes the service from the car's service list
		freeMUList.dequeue(bay); //Removes the bay from free bay list
		bay->incrementCount();
		temp->setBay(bay);//sets bay to that car
		temp->setStatus(STATUS_SERV); //Changes car Status
		centerStatistics.addBayUtilization(bay, ser, temp);//records the timestep utilization of the type of this bay
		int time = temp->addTotalWaitingTime(currentTimestep);
		centerStatistics.addTotalWaitingTime(temp, time);

		serviceCars.enqueue(temp, -(currentTimestep + ser->getDuration())); //Enqueues the car into cars in service based on its completion time
	}

	return true;
}

bool Center::assignElecServiceCar(  int currentTimestep)
{
	//Checks if np free bay is available
	while (!(elecWaitingList.isEmpty() || freeEUList.isEmpty())) {
		Car* temp = nullptr;
		elecWaitingList.dequeue(temp);
		ElecBay* bay;
		Service* ser;
		temp->getSrvList().dequeue(ser);
		freeEUList.dequeue(bay);//Removes the bay from free bay list
		bay->incrementCount();
		temp->setBay(bay);//sets bay to that car
		centerStatistics.addBayUtilization(bay, ser, temp);//records the timestep utilization of the type of this bay
		int time = temp->addTotalWaitingTime(currentTimestep);
		centerStatistics.addTotalWaitingTime(temp, time);
	
		temp->setStatus(STATUS_SERV); //Changes car Status
		serviceCars.enqueue(temp, -(currentTimestep + ser->getDuration()));//Enqueues the car into cars in service based on its completion time
	}
	return true;
}

bool Center::vipassignElecServiceCar(int currentTimestep)
{
	while (!(vipelecWaitingList.isEmpty() || freeEUList.isEmpty())) {
		Car* temp = nullptr;
		vipelecWaitingList.dequeue(temp);
		ElecBay* bay;
		Service* ser;
		temp->getSrvList().dequeue(ser);
		freeEUList.dequeue(bay);//Removes the bay from free bay list
		bay->incrementCount();
		temp->setBay(bay);//sets bay to that car
		centerStatistics.addBayUtilization(bay, ser, temp);//records the timestep utilization of the type of this bay
		int time = temp->addTotalWaitingTime(currentTimestep);
		centerStatistics.addTotalWaitingTime(temp, time);

		temp->setStatus(STATUS_SERV); //Changes car Status
		serviceCars.enqueue(temp, -(currentTimestep + ser->getDuration()));//Enqueues the car into cars in service based on its completion time
	}
	return true;
}

bool Center::assignWashServiceCar( int currentTimestep)
{
	//Checks if no free bay is available
	while (!(washWaitingList.isEmpty() || freeWUList.isEmpty())) {
		Car* temp = nullptr;
		washWaitingList.dequeue(temp);
		//Checks if the waiting list has a car or not
		WashBay* bay;
		Service* ser;
		temp->getSrvList().dequeue(ser);
		freeWUList.peek(bay);//Removes the bay from free bay list
		bay->incrementCount();
		if (bay->getCarCount() == bay->getCapacity()) freeWUList.dequeue(bay);
		temp->setBay(bay);//sets bay to that car
		centerStatistics.addBayUtilization(bay, ser, temp);//records the timestep utilization of the type of this bay
		temp->setStatus(STATUS_SERV); //Changes car Status
		int time = temp->addTotalWaitingTime(currentTimestep);
		centerStatistics.addTotalWaitingTime(temp, time);
	
		serviceCars.enqueue(temp, -(currentTimestep + ser->getDuration())); //Enqueues the car into cars in service based on its completion time
	}
	return true;
}
bool Center::vipassignWashServiceCar(int currentTimestep)
{
	while (!(vipwashWaitingList.isEmpty() || freeWUList.isEmpty())) {
		Car* temp = nullptr;
		vipwashWaitingList.dequeue(temp);
		//Checks if the waiting list has a car or not
		WashBay* bay;
		Service* ser;
		temp->getSrvList().dequeue(ser);
		freeWUList.peek(bay);//Removes the bay from free bay list
		bay->incrementCount();
		if (bay->getCarCount() == bay->getCapacity()) freeWUList.dequeue(bay);
		temp->setBay(bay);//sets bay to that car
		centerStatistics.addBayUtilization(bay, ser, temp);//records the timestep utilization of the type of this bay
		temp->setStatus(STATUS_SERV); //Changes car Status
		int time = temp->addTotalWaitingTime(currentTimestep);
		centerStatistics.addTotalWaitingTime(temp, time);

		serviceCars.enqueue(temp, -(currentTimestep + ser->getDuration())); //Enqueues the car into cars in service based on its completion time
	}
	return true;
}
void Center::assignService( int currentTimestep)
{
	//Calls all three assign service car functions
	vipassignMechServiceCar(currentTimestep);
	vipassignElecServiceCar(currentTimestep);
	vipassignWashServiceCar(currentTimestep);
	assignMechServiceCar(currentTimestep);
	assignWashServiceCar(currentTimestep);
	assignElecServiceCar(currentTimestep);
}

void Center::toFinishList(Car* car, int currentTimestep)
{
	car->setFT(currentTimestep); // sets the finish time of the car to the current timestep
	car->setStatus(STATUS_FNSH);
	finishedCars.push(car); //pushes the finished car into finished car stack
	centerStatistics.incrementFinishedCount();
	centerStatistics.addFinishedCarWT(car);
	return;
}

bool Center::checkService(int currentTimestep)
{
	Car* temp = nullptr;
	int timestep;
	bool serv = true;//get the car set to finish a service first and its predicted finish timestep
	//Check if the current timestep and the predicted timestep are equal which shows whether the car finished a service or not
	while (serviceCars.peek(temp, timestep)) {
		if (timestep == -currentTimestep) {
			serviceCars.dequeue(temp, timestep);
			
			

			serv = handleNextService(temp, currentTimestep);

			if (serv == false) {
				//transfer the car to finished stack
				toFinishList(temp, currentTimestep);
			}
		} else return false;
	}
	//if next service couldn't be handled then that would mean that the car finished all services
	return true;
}

// distributes any idle cars to the correct list
int Center::distributeIdleCars(int currentTimestep) {
	int distributedCars = 0;
	while (!idleList.isEmpty()) {
		Car* car = nullptr;
		idleList.peek(car);
		int VT = car->getVT();

		// terminates if the arrival time is not equal to the current timestep (cars have not arrived yet)
		// this is completely reliant on the fact that the idle list is ordered
		if (VT != currentTimestep) return distributedCars;

		idleList.dequeue(car);
		distributedCars++;

		// moves to ready if VT == PT, late if VT > PT, and early otherwise
		if (VT == car->getPT()) {
			car->setStatus(STATUS_REDY);
			onTimeCount++;
			readyList.enqueue(car);
			car->setInitialTimestep(currentTimestep); //records the timestep when the car entered the list
		}
		else if (VT > car->getPT()) {
			car->setStatus(STATUS_LATE);
			car->setCountOnArrival(onTimeCount);
			lateList.enqueue(car);
			car->setInitialTimestep(currentTimestep);
		}
		else {
			car->setStatus(STATUS_ERLY);
			earlyList.enqueue(car, -car->getPT());
		}
	}

	return distributedCars;
}

int Center::vipdistributeIdleCars(int currentTimestep)
{
	int distributedCars = 0;
	while (!vipIdleList.isEmpty()) {
		Car* car = nullptr;
		vipIdleList.peek(car);
		int VT = car->getVT();

		// terminates if the arrival time is not equal to the current timestep (cars have not arrived yet)
		// this is completely reliant on the fact that the idle list is ordered
		if (VT != currentTimestep) return distributedCars;

		vipIdleList.dequeue(car);
		distributedCars++;

		// moves to ready if VT == PT, late if VT > PT, and early otherwise
		if (VT == car->getPT()) {
			car->setStatus(STATUS_REDY);
			onTimeCount++;
			vipReadyList.enqueue(car);
			car->setInitialTimestep(currentTimestep); //records the timestep when the car entered the list
		}
		else if (VT > car->getPT()) {
			car->setStatus(STATUS_LATE);
			car->setCountOnArrival(onTimeCount);
			vipLateList.enqueue(car);
			car->setInitialTimestep(currentTimestep);
		}
		else {
			car->setStatus(STATUS_ERLY);
			vipEarlyList.enqueue(car, -car->getPT());
		}
	}

	return distributedCars;
}

void Center::rescheduleCar(Car* car, int currentTimestep) {
	// sets a random VT and PT for the car, with the VT being the current timestep + random number between
	// 1 and 7 and the PT being PT old + a random number between 1 and 6
	int VTNew = (currentTimestep + (rand() % 6) + 1);
	int PTNew = (car->getPT() + (rand() % 5) + 1);
	if (car->getrank() == NORMAL)
		idleList.reschedule(car, VTNew, PTNew);
	else
		vipIdleList.reschedule(car, VTNew, PTNew);
}

void Center::handleEarlyCars(int currentTimestep, int distributedCars) {
	Car* rescheduledCar = earlyList.removeRandomCar(Presc); // reschedule a random car
	if (rescheduledCar) { rescheduleCar(rescheduledCar, currentTimestep); 
	centerStatistics.incrementReschedulingCount();
	}

	// moves 3 early cars up to ready if 0 cars have been distributed from idle this timestep
	if (readyList.isEmpty() && distributedCars == 0) {
		for (int i = 0; i < 3; i++) {
			Car* car = nullptr;
			int _ = 0;
			earlyList.dequeue(car, _);

			if (!car) return;

			car->setStatus(STATUS_REDY);
			onTimeCount++;
			readyList.enqueue(car);
			
		}
	}

	// moves a car to ready if its appointment time is equal to its current timestep
	Car* car = nullptr;
	int PT = 0;
	while (earlyList.peek(car, PT) && car && PT == currentTimestep) {
		earlyList.dequeue(car, PT);

		car->setStatus(STATUS_REDY);
		onTimeCount++;
		readyList.enqueue(car);
		  

		car = nullptr;
		PT = 0;
	}
}

void Center::viphandleEarlyCars(int currentTimestep, int distributedCars)
{
	Car* rescheduledCar = vipEarlyList.removeRandomCar(Presc); // reschedule a random car
	if (rescheduledCar) {
		rescheduleCar(rescheduledCar, currentTimestep);
		centerStatistics.incrementReschedulingCount();
	}

	// moves 3 early cars up to ready if 0 cars have been distributed from idle this timestep
	if (vipReadyList.isEmpty() && distributedCars == 0) {
		for (int i = 0; i < 3; i++) {
			Car* car = nullptr;
			int _ = 0;
			vipEarlyList.dequeue(car, _);

			if (!car) return;

			car->setStatus(STATUS_REDY);
			onTimeCount++;
			vipReadyList.enqueue(car);

		}
	}

	// moves a car to ready if its appointment time is equal to its current timestep
	Car* car = nullptr;
	int PT = 0;
	while (vipEarlyList.peek(car, PT) && car && PT == currentTimestep) {
		vipEarlyList.dequeue(car, PT);

		car->setStatus(STATUS_REDY);
		onTimeCount++;
		vipReadyList.enqueue(car);


		car = nullptr;
		PT = 0;
	}
}

void Center::handleLateCars(int currentTimestep) {
	Car* cancelledCar=nullptr;
	if (Pcancel > 0) {
		cancelledCar = lateList.cancelRandomCar(Pcancel); //cancels a late car randomly if it meets the probability
	}
	if (cancelledCar) { cancelCar(cancelledCar, currentTimestep); cancelledCar->setFT(currentTimestep); centerStatistics.addFinishedCarWT(cancelledCar); cancelledCar->setStatus(STATUS_CNCL); centerStatistics.incrementCancellationCount(); }
	Car* car = nullptr;
	int carsTransferred = 0;
	while (lateList.peek(car) && (onTimeCount >= car->getCountOnArrival() + 2 || readyList.isEmpty())) {
		if (carsTransferred == 2) return;
		lateList.dequeue(car);

		car->setStatus(STATUS_REDY);
		onTimeCount++;
		readyList.enqueue(car);
		int time = car->addTotalWaitingTime(currentTimestep); //adds the waiting time between late and ready!
		centerStatistics.addTotalWaitingTime(car,time);

		car = nullptr;
		carsTransferred++;
	}
}
void Center::viphandleLateCars(int currentTimestep)
{
	Car* cancelledCar = vipLateList.cancelRandomCar(Pcancel); //cancels a late car randomly if it meets the probability
	if (cancelledCar) { cancelCar(cancelledCar, currentTimestep); cancelledCar->setFT(currentTimestep); centerStatistics.addFinishedCarWT(cancelledCar); cancelledCar->setStatus(STATUS_CNCL); centerStatistics.incrementCancellationCount(); }
	Car* car = nullptr;
	int carsTransferred = 0;
	while (vipLateList.peek(car) && onTimeCount >= car->getCountOnArrival() + 2) {
		if (carsTransferred == 2) return;
		vipLateList.dequeue(car);

		car->setStatus(STATUS_REDY);
		onTimeCount++;
		vipReadyList.enqueue(car);
		int time = car->addTotalWaitingTime(currentTimestep); //adds the waiting time between late and ready!
		centerStatistics.addTotalWaitingTime(car, time);

		car = nullptr;
		carsTransferred++;
	}
}
Car* Center::handleCarAfterDiag(Car* car, int currentTimestep) {
	if (rand() % 100 < Pcancel) {
		cancelCar(car, currentTimestep);
		car->setFT(currentTimestep);
		car->setStatus(STATUS_CNCL);
		centerStatistics.addFinishedCarWT(car);
		centerStatistics.incrementCancellationCount();
		return car;
	}
	return nullptr;
}



bool Center::runSimulation(int currentTimestep) {
	int vipdistributedCars = vipdistributeIdleCars(currentTimestep);
	int distributedCars = distributeIdleCars(currentTimestep);
	viphandleEarlyCars(currentTimestep, vipdistributedCars);
	handleEarlyCars(currentTimestep, distributedCars);
	viphandleLateCars(currentTimestep);
	handleLateCars(currentTimestep);
	vipreadyToDiag(currentTimestep);
	readyToDiag(currentTimestep);
	handleDiagnosis(currentTimestep);
	assignService(currentTimestep);
	checkService(currentTimestep);

	if (endSimulation()) return false;
	
	return true;
	
}

bool Center::endSimulation()
{
	if (centerStatistics.getFinishedCount() + centerStatistics.getCancellationCount() == centerStatistics.getTotalCars()) return true; //checks if all cars have been served
	return false;
}

bool Center::runTestSimulation(int currentTimestep) {

	if (cancelledCars.getCount() + finishedCars.getCount() == 1000) {
		return false;
	}

	// picking top 50 cars from the IDLE list and distributing them randomly
	for (int i = 0; i < 50; i++) {
		Car* car = nullptr;
		idleList.dequeue(car);

		if (!car) break;
		car->setStatus((CarStatus)((rand() % 3) + 1));

		switch (car->getStatus()) {
		case STATUS_ERLY:
			earlyList.enqueue(car, -car->getPT());
			break;
		case STATUS_LATE:
			lateList.enqueue(car);
			break;
		case STATUS_REDY:
			readyList.enqueue(car);
			break;
		}
	}

	// moving top 6 cars from the ERLY list to the REDY list
	for (int i = 0; i < 6; i++) {
		Car* car = nullptr;
		int _;
		earlyList.dequeue(car, _);
		if (!car) break;
		readyList.enqueue(car);
		car->setStatus(STATUS_REDY);
	}

	// cancel a random car and move it to cncl (10% chance)
	Car* cancelledCar = lateList.cancelRandomCar(10);
	if (cancelledCar) {cancelCar(cancelledCar, currentTimestep); cancelledCar->setStatus(STATUS_CNCL);}

	// moving top 6 cars from the LATE list to the REDY list
	for (int i = 0; i < 6; i++) {
		Car* car = nullptr;
		lateList.dequeue(car);
		if (!car) break;
		readyList.enqueue(car);
		car->setStatus(STATUS_REDY);
	}

	// moving cars to all free diagnosis bays
	DiagBay* freeDiagBay = nullptr;
	while (!readyList.isEmpty() && freeDUList.dequeue(freeDiagBay)) {
		freeDiagBay->incrementCount();
		Car* car = nullptr;
		readyList.dequeue(car);

		diagCars.enqueue(car, -(3 + currentTimestep));
		car->setBay(freeDiagBay);
		car->setStatus(STATUS_DIAG);
	}

	// moving cars which are done with their diagnoses
	Car* diagCar = nullptr;
	int finishTimestep;
	while (diagCars.peek(diagCar, finishTimestep)) {
		if (finishTimestep == -currentTimestep) {
			diagCars.dequeue(diagCar, finishTimestep);

			DiagBay* diagBay = (DiagBay*)diagCar->getBay();

			freeDUList.enqueue(diagBay);
			diagCar->setBay(nullptr);
			diagBay->decrementCount();

			if (rand() % 100 < 20) {
				cancelCar(diagCar, currentTimestep);
				continue;
			}

			switch ((ServiceType)(rand() % 3)) {
				case TYPE_MU:
					mechWaitingList.enqueue(diagCar);
					break;
				case TYPE_WU:
					washWaitingList.enqueue(diagCar);
					break;
				case TYPE_EU:
					elecWaitingList.enqueue(diagCar);
					break;
			}

			diagCar->setStatus(STATUS_WAIT);
		} else break;
	}

	//picking 6 cars from all WAIT lists and assigning them to bays
	for (int i = 0; i < 6; i++) {
		if (!freeMUList.isEmpty()) {
			Car* car = nullptr;
			mechWaitingList.peek(car);
			if (car) {
				if (assignToRandomBay(car, currentTimestep)) {mechWaitingList.dequeue(car); car->setStatus(STATUS_SERV);}
				else car->setStatus(STATUS_WAIT);
			}
		}
		if (!freeWUList.isEmpty()) {
			Car* car = nullptr;
			washWaitingList.peek(car);
			if (car) {
				if (assignToRandomBay(car, currentTimestep)) {washWaitingList.dequeue(car); car->setStatus(STATUS_SERV);}
				else car->setStatus(STATUS_WAIT);
			}
		}
		if (!freeEUList.isEmpty()) {
			Car* car = nullptr;
			elecWaitingList.peek(car);
			if (car) {
				if (assignToRandomBay(car, currentTimestep)) {elecWaitingList.dequeue(car); car->setStatus(STATUS_SERV);}
				else car->setStatus(STATUS_WAIT);
			}
		}
	}

	// finish bay utilization and return bays to their list if applicable, plus moving cars to appropriate lists
	Car* servCar = nullptr;
	while (serviceCars.peek(servCar, finishTimestep)) {
		if (finishTimestep == -currentTimestep) {
			serviceCars.dequeue(servCar, finishTimestep);

			Bay* bay = servCar->getBay();

			switch (getTypeFromBayPointer(bay)) {
				case TYPE_MU:
					freeMUList.enqueue((MechBay*)bay);
					break;
				case TYPE_WU:
					if (bay->getCarCount() == 3) freeWUList.enqueue((WashBay*)bay);
					break;
				case TYPE_EU:
					freeEUList.enqueue((ElecBay*)bay);
					break;
			}
			servCar->setBay(nullptr);
			bay->decrementCount();

			if (rand() % 100 < 40) {finishCar(servCar, currentTimestep); continue;}
			else {
				switch ((ServiceType)(rand() % 3)) {
					case TYPE_MU:
						mechWaitingList.enqueue(servCar);
						break;
					case TYPE_WU:
						washWaitingList.enqueue(servCar);
						break;
					case TYPE_EU:
						elecWaitingList.enqueue(servCar);
						break;
				}
			}
			servCar->setStatus(STATUS_WAIT);
		} else break; 
	}

	return true;
}

void Center::finishCar(Car* car, int currentTimestep) {
	car->setFT(currentTimestep);
	finishedCars.push(car);
	car->setStatus(STATUS_FNSH);
}

void Center::cancelCar(Car* car, int currentTimestep) {
	car->setCT(currentTimestep);
	cancelledCars.push(car);
	car->setStatus(STATUS_CNCL);
}


static ServiceType getTypeFromBayPointer(Bay* bay) {
	if (dynamic_cast<MechBay*>(bay)) return TYPE_MU;
	else if (dynamic_cast<WashBay*>(bay)) return TYPE_WU;
	else if (dynamic_cast<ElecBay*>(bay)) return TYPE_EU;
	else return TYPE_MU;
}

bool Center::assignToRandomBay(Car* car, int currentTimestep) {
	int value = rand() % 100;

	if (value < 60) return assignToMech(car, currentTimestep);
	else if (value < 90) return assignToElec(car, currentTimestep);
	else return assignToWash(car, currentTimestep);
}

bool Center::assignToWash(Car* car, int currentTimestep) {
	WashBay* freeWashBay = nullptr;
	freeWUList.peek(freeWashBay);

	if (!freeWashBay) return false;

	freeWashBay->incrementCount();

	if (freeWashBay->getCapacity() == freeWashBay->getCarCount()) freeWUList.dequeue(freeWashBay);

	serviceCars.enqueue(car, -(4 + currentTimestep));
	car->setBay(freeWashBay);
	return true;
}

bool Center::assignToMech(Car* car, int currentTimestep) {
	MechBay* freeMechBay = nullptr;
	freeMUList.dequeue(freeMechBay);

	if (!freeMechBay) return false;

	freeMechBay->incrementCount();

	serviceCars.enqueue(car, -(4 + currentTimestep));
	car->setBay(freeMechBay);
	return true;
}

bool Center::assignToElec(Car* car, int currentTimestep) {
	ElecBay* freeElecBay = nullptr;
	freeEUList.dequeue(freeElecBay);

	if (!freeElecBay) return false;

	freeElecBay->incrementCount();

	serviceCars.enqueue(car, -(4 + currentTimestep));
	car->setBay(freeElecBay);
	return true;
}

void Center::allocateBays(int count) {
	for (int i = 0; i < count; i++) {
		DiagBay* diagBay = new DiagBay();
		MechBay* mechBay = new MechBay();
		WashBay* washBay = new WashBay(3);
		ElecBay* elecBay = new ElecBay();

		freeDUList.enqueue(diagBay);
		freeMUList.enqueue(mechBay);
		freeWUList.enqueue(washBay);
		freeEUList.enqueue(elecBay);
	}
}

void Center::allocateNewBays(Bay* bay, int number, int cap)
{
	if (dynamic_cast<MechBay*>(bay)) {
		for (int i = 0;i < number;i++) {
			MechBay* dummy = new MechBay();
			freeMUList.enqueue(dummy);
		}
	}
	else if (dynamic_cast<WashBay*>(bay)) {
		for (int i = 0;i < number;i++) {
			WashBay* dummy = new WashBay(cap);
			freeWUList.enqueue(dummy);
		}
	}
	else if (dynamic_cast<ElecBay*>(bay)) {
		for (int i = 0;i < number;i++) {
			ElecBay* dummy = new ElecBay();
			freeEUList.enqueue(dummy);
		}
	}
	else if (dynamic_cast<DiagBay*>(bay)) {
		for (int i = 0;i < number;i++) {
			DiagBay* dummy = new DiagBay();
			freeDUList.enqueue(dummy);
		}
	}
}

void Center::printAll(UI* X)
{
	X->printQueue(idleList);
	X->printSpacing();
	X->printPriQueue(earlyList);
	X->printSpacing();
	X->printQueue(lateList);
	X->printSpacing();
	X->printQueue(readyList);
	X->printSpacing();
	X->printQueue(freeDUList);
	X->printSpacing();
	X->printPriQueue(diagCars);
	X->printSpacing();
	X->printQueue(mechWaitingList);
	X->printSpacing();
	X->printQueue(elecWaitingList);
	X->printSpacing();
	X->printQueue(washWaitingList);
	X->printSpacing();
	X->printQueue(freeMUList);
	X->printSpacing();
	X->printQueue(freeEUList);
	X->printSpacing();
	X->printQueue(freeWUList);
	X->printSpacing();
	X->printPriQueue(serviceCars);
	X->printSpacing();
	X->printStack(cancelledCars);
	X->printSpacing();
	X->printStack(finishedCars);
	X->printSpacing();
}

void Center::generateIdles() {
	for (int i = 0; i < 100; i++) {
		Car* car = new Car(i, 2*i + (rand() % 10) + 3, 2*i + (rand() % 3), 3);

		idleList.enqueue(car);
		car->setStatus(STATUS_IDLE);
	}
}