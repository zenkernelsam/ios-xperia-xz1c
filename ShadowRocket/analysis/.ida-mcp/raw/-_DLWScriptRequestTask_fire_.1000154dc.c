// -[DLWScriptRequestTask fire] @ 0x1000154dc
void __cdecl -[DLWScriptRequestTask fire](DLWScriptRequestTask *self, SEL a2)
{
  DLWScriptRequest *v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptRequestTask request](self, "request"));
  -[DLWScriptRequest doRequestTask:](v3, "doRequestTask:", self);
  objc_release(v3);
}
