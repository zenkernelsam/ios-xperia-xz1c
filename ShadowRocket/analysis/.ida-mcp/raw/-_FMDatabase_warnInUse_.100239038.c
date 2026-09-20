// -[FMDatabase warnInUse] @ 0x100239038
void __cdecl -[FMDatabase warnInUse](FMDatabase *self, SEL a2)
{
  NSLog(&CFSTR("The FMDatabase %@ is currently in use.").isa, a2, self);
}
