// -[DLWWebKitRuntime webView:runJavaScriptTextInputPanelWithPrompt:defaultText:initiatedByFrame:completionHandler:] @ 0x100127bc0
void __cdecl -[DLWWebKitRuntime webView:runJavaScriptTextInputPanelWithPrompt:defaultText:initiatedByFrame:completionHandler:](
        DLWWebKitRuntime *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v9; // x19
  void (__fastcall **v10)(id, _QWORD); // x20
  DLWWebKitRuntimeDelegate *v11; // x22
  DLWWebKitRuntimeDelegate *v12; // x21

  v9 = objc_retain(a4);
  v10 = (void (__fastcall **)(id, _QWORD))objc_retain(a7);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime delegate](self, "delegate"));
  objc_release(v11);
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntime delegate](self, "delegate"));
    -[DLWWebKitRuntimeDelegate didReceiveTextInputPanelWithPrompt:completionHandler:](
      v12,
      "didReceiveTextInputPanelWithPrompt:completionHandler:",
      v9,
      v10);
    objc_release(v12);
  }
  else
  {
    v10[2](v10, 0);
  }
  objc_release(v10);
  objc_release(v9);
}
