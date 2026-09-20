// -[DLWHTTP2MitmSession queueClientData:] @ 0x1000f110c size=0x74
void __cdecl -[DLWHTTP2MitmSession queueClientData:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableData *v5; // x21

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession pendingClientData](self, "pendingClientData"));
    -[NSMutableData appendData:](v5, "appendData:", v4);
    objc_release(v5);
    -[DLWHTTP2MitmSession setClientWriteBlocked:](self, "setClientWriteBlocked:", 1);
    -[DLWHTTP2MitmSession updateUpstreamReadControl](self, "updateUpstreamReadControl");
  }
  objc_release(v4);
}