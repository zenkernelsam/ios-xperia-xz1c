// -[DLWDNSServer setHost:] @ 0x100078db4
void __cdecl -[DLWDNSServer setHost:](DLWDNSServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_host, a3);
}
