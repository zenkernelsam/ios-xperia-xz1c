// -[DLWPolicyFeedback .cxx_destruct] @ 0x1000a15c4
void __cdecl -[DLWPolicyFeedback .cxx_destruct](DLWPolicyFeedback *self, SEL a2)
{
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong(&self->_group, 0);
}
