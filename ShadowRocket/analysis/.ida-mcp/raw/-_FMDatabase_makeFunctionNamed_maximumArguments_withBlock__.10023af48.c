// -[FMDatabase makeFunctionNamed:maximumArguments:withBlock:] @ 0x10023af48
// local variable allocation has failed, the output may be wrong!
// attributes: thunk
void __cdecl -[FMDatabase makeFunctionNamed:maximumArguments:withBlock:](
        FMDatabase *self,
        SEL a2,
        id a3,
        int a4,
        id a5)
{
  -[FMDatabase makeFunctionNamed:arguments:block:](self, "makeFunctionNamed:arguments:block:", a3, *(_QWORD *)&a4, a5);
}
