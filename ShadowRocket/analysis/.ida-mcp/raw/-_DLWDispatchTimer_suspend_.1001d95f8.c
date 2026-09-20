// -[DLWDispatchTimer suspend] @ 0x1001d95f8
void __cdecl -[DLWDispatchTimer suspend](DLWDispatchTimer *self, SEL a2)
{
  OS_dispatch_source *v3; // x0
  OS_dispatch_source *v4; // x20
  unsigned __int8 v5; // w21
  OS_dispatch_source *v6; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
  if ( v3 )
  {
    v4 = v3;
    v5 = -[DLWDispatchTimer suspended](self, "suspended");
    objc_release(v4);
    if ( (v5 & 1) == 0 )
    {
      -[DLWDispatchTimer setSuspended:](self, "setSuspended:", 1);
      v6 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
      dispatch_suspend((dispatch_object_t)v6);
      objc_release(v6);
    }
  }
}
