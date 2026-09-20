// -[FMDatabase setBusyRetryTimeout:] @ 0x100238a0c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[FMDatabase setBusyRetryTimeout:](FMDatabase *self, SEL a2, int a3)
{
  NSLog(&CFSTR("%s:%d").isa, a2, *(_QWORD *)&a3, "-[FMDatabase setBusyRetryTimeout:]", 357);
  NSLog(&CFSTR("FMDB: setBusyRetryTimeout does nothing, please use setMaxBusyRetryTimeInterval:").isa);
}
