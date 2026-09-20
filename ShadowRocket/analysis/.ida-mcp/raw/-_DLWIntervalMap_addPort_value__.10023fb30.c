// -[DLWIntervalMap addPort:value:] @ 0x10023fb30
void __cdecl -[DLWIntervalMap addPort:value:](DLWIntervalMap *self, SEL a2, unsigned __int16 a3, unsigned __int64 a4)
{
  void *imap; // x0
  __int16 v5; // [xsp+Eh] [xbp-12h] BYREF
  unsigned __int64 v6; // [xsp+10h] [xbp-10h] BYREF
  unsigned __int16 v7; // [xsp+1Eh] [xbp-2h] BYREF

  v7 = a3;
  v6 = a4;
  imap = self->_imap;
  v5 = a3 + 1;
  sub_10023F9FC(imap, &v7, &v5, &v6);
}
