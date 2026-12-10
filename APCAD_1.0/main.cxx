#include "sessionhandler.h"
#include <time.h>
#include <stdlib.h> 
#include <iomanip>


using std::ios;
using namespace std;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

int main(int argc, char** argv){    
    cout << "**************************************************************************************" << endl;
    cout << "********************** ANALYSIS PROGRAM FOR CONTINUOUS-ANGLE DSAM ********************" << endl;
    cout << "**************************************************************************************" << endl;
    cout << std::fixed << std::setprecision(1);
    
    //init random seed
    srand (time(NULL));
    
/// session handler instance
    SessionHandler* session = SessionHandler::getInstance();
    session->StartGUISession(argc, argv);
    
return 0;
}

