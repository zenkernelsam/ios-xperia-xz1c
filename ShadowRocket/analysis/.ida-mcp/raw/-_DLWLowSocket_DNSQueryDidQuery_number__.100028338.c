// -[DLWLowSocket DNSQueryDidQuery:number:] @ 0x100028338 size=0x4c
void __cdecl -[DLWLowSocket DNSQueryDidQuery:number:](DLWLowSocket *self, SEL a2, id a3, int a4)
{
  id v5; // x19

  v5 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v5, "fallback") )
    objc_msgSend(v5, "close");
  else
    -[DLWLowSocket sendDNSQuery:](self, "sendDNSQuery:", v5);
  objc_release(v5);
}