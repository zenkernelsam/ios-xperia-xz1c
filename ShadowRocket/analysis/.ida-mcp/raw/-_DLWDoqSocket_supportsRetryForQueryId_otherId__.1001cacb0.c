// -[DLWDoqSocket supportsRetryForQueryId:otherId:] @ 0x1001cacb0 size=0x44
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWDoqSocket supportsRetryForQueryId:otherId:](
        DLWDoqSocket *self,
        SEL a2,
        unsigned __int16 a3,
        unsigned __int16 a4)
{
  if ( -[DLWDNSBaseSocket failed](self, "failed", a3, a4) || -[DLWDNSBaseSocket pending](self, "pending") )
    return 0;
  else
    return -[DLWDNSBaseSocket connected](self, "connected");
}