// -[DLWRegexRule .cxx_destruct] @ 0x100101df4
void __cdecl -[DLWRegexRule .cxx_destruct](DLWRegexRule *self, SEL a2)
{
  objc_storeStrong((id *)&self->_regex, 0);
  objc_storeStrong((id *)&self->_policy, 0);
  objc_storeStrong((id *)&self->_url, 0);
  objc_storeStrong((id *)&self->_replacement, 0);
  objc_storeStrong((id *)&self->_pattern, 0);
}
