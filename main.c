#include "controller/app.h"
#include <proto/exec.h>
#include <proto/dos.h>

int main(void)
{
    if (!AppRun())
    {
        /* If the application fails to start or encounters a fatal error,
         * return failure code.  Print nothing to avoid requiring dos stubs.
         */
        return RETURN_FAIL;
    }
    return RETURN_OK;
}
