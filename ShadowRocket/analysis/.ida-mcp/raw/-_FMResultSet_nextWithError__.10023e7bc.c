// -[FMResultSet nextWithError:] @ 0x10023e7bc
bool __cdecl -[FMResultSet nextWithError:](FMResultSet *self, SEL a2, id *a3)
{
  return -[FMResultSet internalStepWithError:](self, "internalStepWithError:", a3) == 100;
}
