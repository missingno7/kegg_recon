/* Schedule and apply timed changes to level tiles. */
#include "game.h"
extern int temp;
extern struct BrickCell *cell_cursor;
extern struct BrickCell brick_code_map[288];
extern unsigned char brick_code_mapping[];
void draw_level_tile_on_pages(int column, int cell_index, int tile_id);
extern int timed_change_count;
void tick_level_change_queue(void);
extern struct TimedLevelChange *timed_change_cursor;
extern struct TimedLevelChange timed_change_records[];
extern int timed_event_cursor;
void apply_timed_level_change(void);
extern int work_value;
extern struct EnemyStageTuning gameplay_tuning_by_stage[];
void process_timed_level_changes(void);
void queue_timed_level_change(int replacement_tile, int cell_index);

#define TIMED_CHANGE_CAPACITY 0x120
#define TIMED_CHANGE_STRIDE 9

void process_timed_level_changes(void)
{
    if (timed_change_count != 0)
        tick_level_change_queue();
}

void tick_level_change_queue(void)
{
    timed_change_cursor = timed_change_records;
    for (timed_event_cursor = 0; timed_event_cursor < timed_change_count; ++timed_event_cursor) {
        if (--timed_change_cursor->ticks_remaining == 0) {
            apply_timed_level_change();
            continue;
        }
        timed_change_cursor += 1;
    }
}

void apply_timed_level_change(void)
{
    temp = timed_change_cursor->cell_index % LEVEL_COLUMN_COUNT;
    work_value = timed_change_cursor->cell_index - temp;
    cell_cursor = brick_code_map;
    cell_cursor += temp + work_value;
    cell_cursor->tile_code = timed_change_cursor->replacement_tile;
    cell_cursor->drop_value = brick_code_mapping[timed_change_cursor->replacement_tile];
    draw_level_tile_on_pages(temp, work_value, timed_change_cursor->replacement_tile);
    --timed_change_count;
    if (timed_event_cursor != timed_change_count)
        memcpy(timed_change_cursor, timed_change_cursor + 1, (timed_change_count - timed_event_cursor) * TIMED_CHANGE_STRIDE);
    --timed_event_cursor;
}

void queue_timed_level_change(int replacement_tile, int cell_index)
{
    if (timed_change_count < TIMED_CHANGE_CAPACITY) {
        timed_change_cursor = timed_change_records;
        timed_change_cursor += timed_change_count;
        timed_change_cursor->ticks_remaining = ((int *)((unsigned char *)gameplay_tuning_by_stage + 0x33))[replacement_tile];
        timed_change_cursor->cell_index = cell_index;
        timed_change_cursor->replacement_tile = (unsigned char)replacement_tile;
        ++timed_change_count;
    }
}
