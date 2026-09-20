// +[DLWTunnelControlMessage dataWithObject:] @ 0x1001dc144 size=0x94
id __cdecl +[DLWTunnelControlMessage dataWithObject:](id a1, SEL a2, id a3)
{
  id v3; // x19
  NSData *v4; // x21
  id v5; // x20

  v3 = objc_retain(a3);
  if ( objc_msgSend(v3, "count")
    && +[NSJSONSerialization isValidJSONObject:](&OBJC_CLASS___NSJSONSerialization, "isValidJSONObject:", v3) )
  {
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSJSONSerialization dataWithJSONObject:options:error:](
             &OBJC_CLASS___NSJSONSerialization,
             "dataWithJSONObject:options:error:",
             v3,
             0,
             0));
    v5 = objc_retainAutoreleasedReturnValue(-[NSData dlw_encryptedNetworkData](v4, "dlw_encryptedNetworkData"));
    objc_release(v4);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}