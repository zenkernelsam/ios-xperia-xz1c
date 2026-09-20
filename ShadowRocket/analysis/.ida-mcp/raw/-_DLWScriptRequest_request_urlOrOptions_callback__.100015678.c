// -[DLWScriptRequest request:urlOrOptions:callback:] @ 0x100015678
void __cdecl -[DLWScriptRequest request:urlOrOptions:callback:](DLWScriptRequest *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x21
  id v9; // x24
  id v10; // x22
  DLWScriptRequestTask *v11; // x20
  JSManagedValue *v12; // x22
  JSManagedValue *v13; // x22
  NSMutableArray *v14; // x21

  v8 = objc_retain(a5);
  v9 = objc_retain(a4);
  v10 = objc_retain(a3);
  v11 = -[DLWScriptRequestTask initWithRequest:](
          objc_alloc(&OBJC_CLASS___DLWScriptRequestTask),
          "initWithRequest:",
          self);
  -[DLWScriptRequestTask setMethod:](v11, "setMethod:", v10);
  objc_release(v10);
  v12 = objc_retainAutoreleasedReturnValue(
          +[JSManagedValue managedValueWithValue:andOwner:](
            &OBJC_CLASS___JSManagedValue,
            "managedValueWithValue:andOwner:",
            v9,
            self));
  objc_release(v9);
  -[DLWScriptRequestTask setUrlOrOptions:](v11, "setUrlOrOptions:", v12);
  objc_release(v12);
  v13 = objc_retainAutoreleasedReturnValue(
          +[JSManagedValue managedValueWithValue:andOwner:](
            &OBJC_CLASS___JSManagedValue,
            "managedValueWithValue:andOwner:",
            v8,
            self));
  objc_release(v8);
  -[DLWScriptRequestTask setCallback:](v11, "setCallback:", v13);
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptRequest tasks](self, "tasks"));
  -[NSMutableArray addObject:](v14, "addObject:", v11);
  objc_release(v14);
  -[DLWScriptRequest doRequestTask:](self, "doRequestTask:", v11);
  objc_release(v11);
}
