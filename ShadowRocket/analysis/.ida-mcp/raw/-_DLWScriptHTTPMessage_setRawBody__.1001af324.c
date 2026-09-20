// -[DLWScriptHTTPMessage setRawBody:] @ 0x1001af324
void __cdecl -[DLWScriptHTTPMessage setRawBody:](DLWScriptHTTPMessage *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x0
  __int64 v6; // x0
  JSManagedValue *bodyObject; // x0

  v4 = objc_retain(a3);
  if ( v4 )
  {
    if ( -[DLWScriptHTTPMessage requiresBody](self, "requiresBody")
      || (v5 = objc_opt_class(&OBJC_CLASS___DLWScriptHTTPMessage), (objc_opt_isKindOfClass(self, v5) & 1) != 0) )
    {
      v6 = objc_opt_class(&OBJC_CLASS___NSArray);
      if ( (objc_opt_isKindOfClass(v4, v6) & 1) != 0 )
      {
        -[DLWScriptHTTPMessage setBodyArray:](self, "setBodyArray:", v4);
        bodyObject = self->bodyObject;
        self->bodyObject = 0;
        objc_release(bodyObject);
      }
    }
  }
  objc_release(v4);
}
