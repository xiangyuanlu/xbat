
#include <libagent.h>

#include <agent_pp/snmp_counters.h>

#ifdef AGENTPP_NAMESPACE
using namespace Agentpp;
#endif

unsigned long MibIIsnmpCounters::counter_snmp[SNMP_COUNTERS];

MibIIsnmpCounters::MibIIsnmpCounters() 
{
	reset();
}


void MibIIsnmpCounters::reset()
{
	for (int i=0; i<SNMP_COUNTERS; i++) 
		counter_snmp[i] = 0;
}


