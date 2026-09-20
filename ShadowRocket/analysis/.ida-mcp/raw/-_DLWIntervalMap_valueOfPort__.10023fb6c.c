// -[DLWIntervalMap valueOfPort:] @ 0x10023fb6c
unsigned __int64 __cdecl -[DLWIntervalMap valueOfPort:](DLWIntervalMap *self, SEL a2, unsigned __int16 a3)
{
  unsigned __int16 v4; // [xsp+Eh] [xbp-2h] BYREF

  v4 = a3;
  return *(_QWORD *)sub_10023FB98(self->_imap, &v4);
}
