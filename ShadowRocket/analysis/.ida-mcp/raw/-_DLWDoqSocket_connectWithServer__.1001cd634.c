// -[DLWDoqSocket connectWithServer:] @ 0x1001cd634 size=0x5c
void __cdecl -[DLWDoqSocket connectWithServer:](DLWDoqSocket *self, SEL a2, id a3)
{
  id v4; // x20

  v4 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v4, "isDoQ") & 1) == 0 )
    self->flags |= 0x40u;
  -[DLWDNSBaseSocket setDnsServer:](self, "setDnsServer:", v4);
  objc_release(v4);
  -[DLWDoqSocket connect](self, "connect");
}