// -[DLWBackend success] @ 0x1000ad858 size=0x30
void __cdecl -[DLWBackend success](DLWBackend *self, SEL a2)
{
  DLWPolicyFeedback *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWBackend policyFeedback](self, "policyFeedback"));
  -[DLWPolicyFeedback success](v2, "success");
  objc_release(v2);
}