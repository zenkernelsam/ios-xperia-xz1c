// +[DLWTunnelControlMessage newMessageId] @ 0x1001dc0f8 size=0x4c
id __cdecl +[DLWTunnelControlMessage newMessageId](id a1, SEL a2)
{
  NSUUID *v2; // x19
  NSString *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v2, "UUIDString"));
  objc_release(v2);
  return v3;
}