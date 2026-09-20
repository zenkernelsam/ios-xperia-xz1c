// -[DLWServerManager _calculateServersHash] @ 0x10006d7c8
void __cdecl -[DLWServerManager _calculateServersHash](DLWServerManager *self, SEL a2)
{
  NSMutableArray *v3; // x20
  __int64 v4; // [xsp+0h] [xbp-20h] BYREF
  __int64 v5; // [xsp+8h] [xbp-18h] BYREF

  v4 = 0;
  v5 = 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  -[DLWServerManager _calculateServers:hash0:hash1:](self, "_calculateServers:hash0:hash1:", v3, &v5, &v4);
  objc_release(v3);
  -[DLWServerManager setServersHash0:](self, "setServersHash0:", v5);
  -[DLWServerManager setServersHash1:](self, "setServersHash1:", v4);
}
