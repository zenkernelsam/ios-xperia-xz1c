// -[DLWHostRecord hasAssignedDNSServers] @ 0x100018cf8
bool __cdecl -[DLWHostRecord hasAssignedDNSServers](DLWHostRecord *self, SEL a2)
{
  id v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWHostRecord servers](self, "servers"));
  v3 = objc_msgSend(v2, "count") != 0;
  objc_release(v2);
  return v3;
}
