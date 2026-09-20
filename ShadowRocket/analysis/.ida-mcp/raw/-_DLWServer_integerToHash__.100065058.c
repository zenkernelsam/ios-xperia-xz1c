// -[DLWServer integerToHash:] @ 0x100065058
unsigned __int64 __cdecl -[DLWServer integerToHash:](DLWServer *self, SEL a2, unsigned __int64 a3)
{
  unsigned __int64 v3; // x8

  v3 = 0x94D049BB133111EBLL
     * ((0xBF58476D1CE4E5B9LL * (a3 ^ (a3 >> 30))) ^ ((0xBF58476D1CE4E5B9LL * (a3 ^ (a3 >> 30))) >> 27));
  return v3 ^ (v3 >> 31);
}
