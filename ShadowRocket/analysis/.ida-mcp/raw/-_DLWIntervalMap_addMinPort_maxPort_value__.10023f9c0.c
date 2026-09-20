// -[DLWIntervalMap addMinPort:maxPort:value:] @ 0x10023f9c0
void __cdecl -[DLWIntervalMap addMinPort:maxPort:value:](
        DLWIntervalMap *self,
        SEL a2,
        unsigned __int16 a3,
        unsigned __int16 a4,
        unsigned __int64 a5)
{
  void *imap; // x0
  __int16 v6; // [xsp+Eh] [xbp-12h] BYREF
  unsigned __int64 v7; // [xsp+10h] [xbp-10h] BYREF
  unsigned __int16 v8; // [xsp+1Eh] [xbp-2h] BYREF

  v8 = a3;
  v7 = a5;
  imap = self->_imap;
  v6 = a4 + 1;
  sub_10023F9FC(imap, &v8, &v6, &v7);
}
