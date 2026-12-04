extern int slot_4616f4[];
void func_f39c(unsigned char *index);
void ff430(void)
{
    unsigned char index;
    for (index = 1; index <= 8; index++)
        if (slot_4616f4[index])
            func_f39c(&index);
}
