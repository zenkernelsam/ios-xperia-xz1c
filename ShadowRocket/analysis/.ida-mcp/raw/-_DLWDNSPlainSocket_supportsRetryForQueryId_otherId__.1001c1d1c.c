// -[DLWDNSPlainSocket supportsRetryForQueryId:otherId:] @ 0x1001c1d1c size=0x34
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWDNSPlainSocket supportsRetryForQueryId:otherId:](
        DLWDNSPlainSocket *self,
        SEL a2,
        unsigned __int16 a3,
        unsigned __int16 a4)
{
  DLWRelaySocket *v4; // x0
  bool v5; // w19

  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket relay](self, "relay", a3, a4));
  v5 = v4 == 0;
  objc_release(v4);
  return v5;
}