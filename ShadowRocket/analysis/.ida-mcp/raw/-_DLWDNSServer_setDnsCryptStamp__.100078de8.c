// -[DLWDNSServer setDnsCryptStamp:] @ 0x100078de8
void __cdecl -[DLWDNSServer setDnsCryptStamp:](DLWDNSServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_dnsCryptStamp, a3);
}
