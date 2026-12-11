#include "StopSimActionInitialization.hh"

#include "StopSimEventAction.hh"
#include "StopSimPrimaryGeneratorAction.hh"
#include "StopSimRunAction.hh"
#include "StopSimSteppingAction.hh"

#include "G4GeneralParticleSource.hh"
#include "G4Threading.hh"

void StopSimActionInitialization::Build() const
{
  auto* pga = new StopSimPrimaryGeneratorAction;
  SetUserAction(pga);
  SetUserAction(new StopSimSteppingAction);
  SetUserAction(new StopSimEventAction);
  // sequential: this is the only thread, it also does the run bookkeeping;
  // worker threads need no run action (the master's does everything)
  if (G4Threading::IsMasterThread())
    SetUserAction(new StopSimRunAction(fPhysList, pga->GetParticleGun(), fDetector, false));
}

void StopSimActionInitialization::BuildForMaster() const
{
  // The master generates no events, but needs a particle source: it creates
  // the shared /gps/ commands (the source settings are shared by all threads)
  // and tells the run action which ion and energy the beam has.
  SetUserAction(new StopSimRunAction(fPhysList, new G4GeneralParticleSource, fDetector, true));
}
