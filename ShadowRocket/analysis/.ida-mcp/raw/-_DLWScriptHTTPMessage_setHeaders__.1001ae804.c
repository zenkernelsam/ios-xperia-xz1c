// -[DLWScriptHTTPMessage setHeaders:] @ 0x1001ae804
void __cdecl -[DLWScriptHTTPMessage setHeaders:](DLWScriptHTTPMessage *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x0
  JSManagedValue *headersValue; // x0
  NSDictionary *v7; // x8
  NSDictionary *headersObject; // x0
  __int64 v9; // x0
  JSManagedValue *v10; // x0
  JSManagedValue *v11; // x8

  v4 = objc_retain(a3);
  v5 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v4, v5) & 1) != 0 )
  {
    headersValue = self->headersValue;
    self->headersValue = 0;
    objc_release(headersValue);
    v7 = (NSDictionary *)objc_retain(v4);
    headersObject = self->headersObject;
    self->headersObject = v7;
LABEL_5:
    objc_release(headersObject);
    goto LABEL_6;
  }
  v9 = objc_opt_class(&OBJC_CLASS___JSValue);
  if ( (objc_opt_isKindOfClass(v4, v9) & 1) != 0 )
  {
    v10 = objc_retainAutoreleasedReturnValue(
            +[JSManagedValue managedValueWithValue:andOwner:](
              &OBJC_CLASS___JSManagedValue,
              "managedValueWithValue:andOwner:",
              v4,
              self));
    v11 = self->headersValue;
    self->headersValue = v10;
    objc_release(v11);
    headersObject = self->headersObject;
    self->headersObject = 0;
    goto LABEL_5;
  }
LABEL_6:
  objc_release(v4);
}
