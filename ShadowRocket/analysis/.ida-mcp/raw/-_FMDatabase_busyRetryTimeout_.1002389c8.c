// -[FMDatabase busyRetryTimeout] @ 0x1002389c8
int __cdecl -[FMDatabase busyRetryTimeout](FMDatabase *self, SEL a2)
{
  NSLog(&CFSTR("%s:%d").isa, a2, "-[FMDatabase busyRetryTimeout]", 350);
  NSLog(&CFSTR("FMDB: busyRetryTimeout no longer works, please use maxBusyRetryTimeInterval").isa);
  return -1;
}
