// -[DLWDNSTunnel removeDnsSocketForKey:] @ 0x1000db6e4 size=0x1cc
void __cdecl -[DLWDNSTunnel removeDnsSocketForKey:](DLWDNSTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x22
  void *v6; // x21
  id v7; // x22
  NSMutableDictionary *v8; // x23
  OS_dispatch_queue *v9; // x23
  void *v10; // x0
  NSMutableDictionary *v11; // x22
  NSMutableSet *v12; // x22
  NSMutableSet *v13; // x22
  NSMutableSet *v14; // x22
  NSMutableSet *v15; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v5);
  if ( v6 )
  {
    objc_msgSend(v6, "close");
    objc_msgSend(v6, "detachWeakReferences");
    v7 = objc_retain(v6);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
    -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v4);
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3221225472LL;
    block[2] = sub_1000DB8B0;
    block[3] = &unk_100718780;
    block[4] = v7;
    dispatch_async((dispatch_queue_t)v9, block);
    v10 = v9;
  }
  else
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
    -[NSMutableDictionary removeObjectForKey:](v11, "removeObjectForKey:", v4);
    v10 = v11;
  }
  objc_release(v10);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
  -[NSMutableSet removeObject:](v12, "removeObject:", v4);
  objc_release(v12);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel directServers](self, "directServers"));
  -[NSMutableSet removeObject:](v13, "removeObject:", v4);
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel assignServers](self, "assignServers"));
  -[NSMutableSet removeObject:](v14, "removeObject:", v4);
  objc_release(v14);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel fallbackServers](self, "fallbackServers"));
  -[NSMutableSet removeObject:](v15, "removeObject:", v4);
  objc_release(v15);
  objc_release(v6);
  objc_release(v4);
}