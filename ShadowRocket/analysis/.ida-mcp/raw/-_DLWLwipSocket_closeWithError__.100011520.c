// -[DLWLwipSocket closeWithError:] @ 0x100011520 size=0xc
void __cdecl -[DLWLwipSocket closeWithError:](DLWLwipSocket *self, SEL a2, id a3)
{
  -[DLWLwipSocket closeWithError:abort:](self, "closeWithError:abort:", a3, a3 != 0);
}