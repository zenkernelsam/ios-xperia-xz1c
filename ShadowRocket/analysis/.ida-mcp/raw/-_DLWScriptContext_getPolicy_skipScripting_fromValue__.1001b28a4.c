// -[DLWScriptContext getPolicy:skipScripting:fromValue:] @ 0x1001b28a4
bool __cdecl -[DLWScriptContext getPolicy:skipScripting:fromValue:](
        DLWScriptContext *self,
        SEL a2,
        id *a3,
        bool *a4,
        id a5)
{
  id v8; // x22
  DLWBearerToken *v9; // x21

  v8 = objc_retain(a5);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptContext bearerToken](self, "bearerToken"));
  LOBYTE(a4) = -[DLWBearerToken getPolicy:skipScripting:fromValue:](
                 v9,
                 "getPolicy:skipScripting:fromValue:",
                 a3,
                 a4,
                 v8);
  objc_release(v8);
  objc_release(v9);
  return (char)a4;
}
