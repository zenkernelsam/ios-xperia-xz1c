// -[DLWProxyTunnel socketDidDisconnect:withError:] @ 0x1000b15f8 size=0xd8
void __cdecl -[DLWProxyTunnel socketDidDisconnect:withError:](DLWProxyTunnel *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  NSMutableSet *v6; // x21
  unsigned int v7; // w22
  NSMutableSet *v8; // x21
  NSMutableSet *v9; // x21
  unsigned int v10; // w22

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel closingSockets](self, "closingSockets"));
  v7 = (unsigned int)-[NSMutableSet containsObject:](v6, "containsObject:", v5);
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel closingSockets](self, "closingSockets"));
    -[NSMutableSet removeObject:](v8, "removeObject:", v5);
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel closingSockets](self, "closingSockets"));
    if ( -[NSMutableSet count](v9, "count") )
    {
      objc_release(v9);
    }
    else
    {
      v10 = -[DLWProxyTunnel pendingCreateListeners](self, "pendingCreateListeners");
      objc_release(v9);
      if ( v10 )
      {
        -[DLWProxyTunnel setPendingCreateListeners:](self, "setPendingCreateListeners:", 0);
        -[DLWProxyTunnel bindListeners](self, "bindListeners");
      }
    }
  }
  objc_release(v5);
}