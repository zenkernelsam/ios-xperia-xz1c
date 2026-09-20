// -[DLWTailscaleSocket canResolveMagicDNSName:] @ 0x100138820
bool __cdecl -[DLWTailscaleSocket canResolveMagicDNSName:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v3; // x0
  bool v4; // w19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket magicDNSRecordForNameOnQueue:](self, "magicDNSRecordForNameOnQueue:", a3));
  v4 = v3 != 0;
  objc_release(v3);
  return v4;
}
