// -[DLWHysteriaSession didSendPendingDatagramWithLength:] @ 0x10019e148 size=0xac
void __cdecl -[DLWHysteriaSession didSendPendingDatagramWithLength:](
        DLWHysteriaSession *self,
        SEL a2,
        unsigned __int64 a3)
{
  NSData *pendingDatagram; // x0
  DLWNetworkUsage *v6; // x21
  void *v7; // x0
  ngtcp2_conn *conn; // x20
  __int64 v9; // x1

  pendingDatagram = self->pendingDatagram;
  self->pendingDatagram = 0;
  objc_release(pendingDatagram);
  self->lastError = 0;
  v6 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyOutBytes:](v6, "proxyOutBytes:", a3);
  objc_release(v6);
  v7 = -[DLWHysteriaSession flushDeferredControlWrites](self, "flushDeferredControlWrites");
  conn = self->conn;
  if ( conn )
  {
    if ( !self->pendingDatagram )
    {
      v9 = ngtcp2_system_timestamp(v7);
      ngtcp2_conn_update_pkt_tx_time(conn, v9);
    }
  }
}