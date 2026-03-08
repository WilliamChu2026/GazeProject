struct Rack
{
    Rack() : rows(3), cols(2), slotWidth(0.5), slotHeight(0.5), zoffset(0.f) {}
    int rows, cols;
    float slotWidth, slotHeight;
    float zoffset;
    float GetTotalWidth() { return cols * slotWidth; }
    float GetTotalHeight() { return rows * slotHeight; }
};