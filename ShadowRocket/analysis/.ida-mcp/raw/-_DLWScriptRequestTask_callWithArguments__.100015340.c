// -[DLWScriptRequestTask callWithArguments:] @ 0x100015340
void __cdecl -[DLWScriptRequestTask callWithArguments:](DLWScriptRequestTask *self, SEL a2, id a3)
{
  id v4; // x19
  DLWScriptRequestTask *v5; // x20
  JSManagedValue *v6; // x21
  JSValue *v7; // x22
  JSManagedValue *v8; // x21
  JSValue *v9; // x22
  id v10; // x0
  DLWScriptRequest *v11; // x21
  DLWScriptRequest *v12; // x21

  v4 = objc_retain(a3);
  v5 = objc_retain(self);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptRequestTask callback](v5, "callback"));
  v7 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](v6, "value"));
  objc_release(v7);
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptRequestTask callback](v5, "callback"));
    v9 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](v8, "value"));
    v10 = objc_unsafeClaimAutoreleasedReturnValue(-[JSValue callWithArguments:](v9, "callWithArguments:", v4));
    objc_release(v9);
    objc_release(v8);
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptRequestTask request](v5, "request"));
  objc_release(v11);
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptRequestTask request](v5, "request"));
    -[DLWScriptRequest removeTask:](v12, "removeTask:", v5);
    objc_release(v12);
  }
  objc_release(v5);
  objc_release(v4);
}
