// -[DLWDNSQueryScheduler setTimer:] @ 0x1000a3368
void __cdecl -[DLWDNSQueryScheduler setTimer:](DLWDNSQueryScheduler *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_timer, a3);
}
