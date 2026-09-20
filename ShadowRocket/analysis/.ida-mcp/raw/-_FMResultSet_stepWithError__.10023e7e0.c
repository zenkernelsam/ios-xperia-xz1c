// -[FMResultSet stepWithError:] @ 0x10023e7e0
bool __cdecl -[FMResultSet stepWithError:](FMResultSet *self, SEL a2, id *a3)
{
  return -[FMResultSet internalStepWithError:](self, "internalStepWithError:", a3) == 101;
}
