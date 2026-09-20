// -[DLWWebKitRuntime userContentController:didReceiveScriptMessage:] @ 0x100127b4c
void __cdecl -[DLWWebKitRuntime userContentController:didReceiveScriptMessage:](
        DLWWebKitRuntime *self,
        SEL a2,
        id a3,
        id a4)
{
  id v5; // x19
  DLWWebKitRuntimeDelegate *v6; // x21
  DLWWebKitRuntimeDelegate *v7; // x20

  v5 = objc_retain(a4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime delegate](self, "delegate"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime delegate](self, "delegate"));
    -[DLWWebKitRuntimeDelegate didReceiveScriptMessage:](v7, "didReceiveScriptMessage:", v5);
    objc_release(v7);
  }
  objc_release(v5);
}
