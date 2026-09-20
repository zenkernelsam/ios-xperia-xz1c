// -[DLWDispatchTimer resume] @ 0x1001d9570
void __cdecl -[DLWDispatchTimer resume](DLWDispatchTimer *self, SEL a2)
{
  OS_dispatch_source *v3; // x0
  OS_dispatch_source *v4; // x20
  unsigned int v5; // w21
  OS_dispatch_source *v6; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
  if ( v3 )
  {
    v4 = v3;
    v5 = -[DLWDispatchTimer suspended](self, "suspended");
    objc_release(v4);
    if ( v5 )
    {
      -[DLWDispatchTimer setSuspended:](self, "setSuspended:", 0);
      v6 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
      dispatch_resume((dispatch_object_t)v6);
      objc_release(v6);
    }
  }
}
