// -[DLWWebKitRuntime webView:decidePolicyForNavigationAction:decisionHandler:] @ 0x100127d90
void __cdecl -[DLWWebKitRuntime webView:decidePolicyForNavigationAction:decisionHandler:](
        DLWWebKitRuntime *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v7; // x19
  void (__fastcall **v8)(id, _QWORD); // x20
  unsigned int v9; // w21
  DLWLogger *v10; // x22
  const __CFString *v11; // x26
  void *v12; // x23
  void *v13; // x24
  const __CFString *v14; // x0
  __CFString *v15; // x25
  const __CFString *v16; // x8

  v7 = objc_retain(a4);
  v8 = (void (__fastcall **)(id, _QWORD))objc_retain(a5);
  if ( -[DLWWebKitRuntime allowsInternalNavigation](self, "allowsInternalNavigation") )
    v9 = -[DLWWebKitRuntime _isBlankNavigationAction:](self, "_isBlankNavigationAction:", v7);
  else
    v9 = 0;
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( v9 )
      v11 = CFSTR("allow");
    else
      v11 = CFSTR("cancel");
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "request"));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "URL"));
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "absoluteString"));
    v15 = (__CFString *)v14;
    v16 = &stru_100735290;
    if ( v14 )
      v16 = v14;
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("script webkit %@ decide policy for navigation action => %@"),
      v11,
      v16);
    objc_release(v15);
    objc_release(v13);
    objc_release(v12);
    objc_release(v10);
  }
  v8[2](v8, v9);
  objc_release(v8);
  objc_release(v7);
}
