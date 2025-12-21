#ifndef AREXX_H
#define AREXX_H

#include <exec/types.h>
#include <libraries/rexxsyslib.h>

// Function prototypes for ARexx integration
void InitARexx(void);
void ShutdownARexx(void);
LONG ProcessARexxCommand(struct RexxMsg *msg);
void SendARexxResponse(struct RexxMsg *msg, const char *response);

#endif // AREXX_H