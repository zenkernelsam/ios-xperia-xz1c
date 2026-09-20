// -[DLWBackend fallback] @ 0x1000ad888 size=0x30
void __cdecl -[DLWBackend fallback](DLWBackend *self, SEL a2)
{
  DLWPolicyFeedback *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWBackend policyFeedback](self, "policyFeedback"));
  -[DLWPolicyFeedback fallback](v2, "fallback");
  objc_release(v2);
}