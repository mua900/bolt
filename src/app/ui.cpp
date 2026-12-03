#include "ui.hpp"
#include "draw_util.hpp"
#include "util/log.hpp"

namespace bolt
{

    void set_text_editor_cursor(MouseState *mouse, bolt::Rectangle text_area, bolt::Direction dir)
    {
        if (dir) {
            if (direction_is_vertical(dir))
            {
                SDL_SetCursor(mouse->cursor.resize_ns);
            }
            else if (direction_is_horizontal(dir))
            {
                SDL_SetCursor(mouse->cursor.resize_ew);
            }
        }
        else if (text_area.contains_centered(mouse->pos)) {
            SDL_SetCursor(mouse->cursor.text);
        }
        else {
            // SDL checks wheter the cursor set is different so no unnecessary redraws here
            SDL_SetCursor(mouse->cursor.normal);
        }
    }

    void GapBuffer::initialize(int init_buffer_size) {
        buffer = (char*) std::malloc(init_buffer_size);
        buffer_size = init_buffer_size;
        gap_index = 0;
        end_gap = init_buffer_size;
        length = 0;
    }

    void GapBuffer::reset() {
        std::free(buffer);
        buffer = nullptr;
        buffer_size = 0;
        length = 0;
        gap_index = 0;
        end_gap = 0;
    }

    void GapBuffer::append(String string, int where)
    {
        if (!(where <= length && where >= 0)) {
            return;
        }

        if (length + string.size > buffer_size) {
            ASSERT(buffer_size >= 0);
            if (buffer_size == 0)
            {
                initialize(256);
            }
            else
            {
                resize(buffer_size * 2);
            }
        }

        if (where != gap_index)
        {
            move_gap(where);
        }

        for (int i = 0; i < string.size; i++)
        {
            buffer[gap_index + i] = string.data[i];
        }

        length += string.size;
        gap_index += string.size;
    }

    void GapBuffer::remove(int where, int amount)
    {
        if (where + amount > length)
        {
            amount = length - where;
        }

        if (!(where < length && where >= 0))
            return;

        move_gap(where);
        end_gap += amount;
        length -= amount;
    }

    char GapBuffer::get_character(int index)
    {
        if (index < gap_index)
        {
            return buffer[index];
        }
        else
        {
            return buffer[end_gap + index - gap_index];
        }
    }

    void GapBuffer::move_gap(int position)
    {
        if (!(position <= length && position >= 0)) {
            return;
        }

        int start = 0;
        int dest = 0;
        int amount = 0;
        if (position < gap_index) {
            amount = gap_index - position;
            start = position;
            dest = end_gap - amount;
        }
        else {
            amount = position - gap_index;
            start = end_gap;
            dest = gap_index;
        }

        std::memmove(buffer + dest, buffer + start, amount);

        int gap_size = end_gap - gap_index;
        gap_index = position;
        end_gap = gap_index + gap_size;
    }

    void GapBuffer::resize(int size)
    {
        if (size < length) {
            panic("Invalid GapBuffer");
            return;  // failure
        }

        int start_chars = gap_index;
        int end_chars = buffer_size - end_gap;

        char* nbuffer = (char*) std::malloc(size);
        ASSERT(nbuffer);
        std::memcpy(nbuffer, buffer, start_chars);
        std::memcpy(nbuffer + (size - end_chars), buffer + end_gap, end_chars);
        std::free(buffer);

        buffer = nbuffer;
        end_gap = size - end_chars;
        buffer_size = size;
    }

    void GapBuffer::get_string(String_Builder& sb)
    {
    	sb.clear_and_append(String(buffer, gap_index));
    	sb.append(String(buffer + end_gap, length - gap_index));
    }

    void Text_Field::calculate_cursor_from_selection(String string, Font font, bool wrapped)
    {
        auto cursorPosition = get_cursor_from_selection(m_cursor, string, font, wrapped);

        m_cursor_line = cursorPosition.line;
        m_cursor_pixel_x = cursorPosition.pixel_x;
        m_cursor_pixel_y = cursorPosition.pixel_y;
    }

    CursorScreenPosition Text_Field::get_cursor_from_selection(int cursor, String string, Font font, bool wrapped)
    {
        CursorScreenPosition pos = {};

        int line_skip = TTF_GetFontLineSkip(font.font);

        // calculate cursor position
        int cursor_line = 0;
        int cursor_pixel_x = 0;
        size_t cursor_byte = 0;

        bolt::Rectangle area = m_area;

        if (wrapped)
        {
            while (cursor_byte < cursor)
            {
                size_t to_next_newline = 0;
                size_t cursor_character_this_line = 0;

                // measure distance to linebreak
                while (cursor_byte + to_next_newline < cursor && string.data[cursor_byte + to_next_newline] != '\n') {
                    to_next_newline += 1;
                }

                if (to_next_newline == 0) {
                    // a line that is just a newline character
                    cursor_byte += 1;
                    cursor_line += 1;
                }

                if (string.data[cursor_byte + to_next_newline] == '\n') {
                    to_next_newline += 1;  // skip the newline character as well. It is not rendered and don't leave the cursor on it because then it will cause the loop to break
                }

                // measure distance to end of text render area
                TTF_MeasureString(font.font, string.data + cursor_byte, cursor - cursor_byte, area.w, &cursor_pixel_x, &cursor_character_this_line);

                // take the minimum
                cursor_character_this_line = MIN(cursor_character_this_line, to_next_newline);

                if (cursor_character_this_line == 0)
                {
                    break;
                }

                cursor_byte += cursor_character_this_line;

                cursor_line += 1;
            }

            if (cursor_line)
            {
                cursor_line -= 1;  // 0 based indexing instead of 1 based indexing
            }

            int cursor_pixel_y = cursor_line * line_skip;

            pos.line = cursor_line;
            pos.pixel_x = cursor_pixel_x;
            pos.pixel_y = cursor_pixel_y;
            return pos;
        }
        else {
            TTF_MeasureString(font.font, string.data, cursor, MAX_INTEGER, &cursor_pixel_x, nullptr);

            pos.line = 0;
            pos.pixel_x = cursor_pixel_x;
            pos.pixel_y = 0;
        }

        return pos;
    }

    size_t Text_Field::calculate_cursor_from_mouse(bolt::vec2 position, String string, Font font, bool wrapped)
    {
        int line_skip = TTF_GetFontLineSkip(font.font);
        bolt::Rectangle area = m_area;
        int line_count = m_line_count;

        int cursor_line = position.y / line_skip;

        if (cursor_line >= line_count)
        {
            m_cursor_line = m_line_count - 1;
            return m_buffer.length;
        }

        size_t cursor_character = 0;
        int pixel_x = 0;
        int pixel_y = cursor_line * line_skip;

        if (wrapped)
        {
            // calculate what the lines above us add up to in character count
            for (int i = 0; i < cursor_line; i++)
            {
                size_t cursor_character_this_line = 0;

                TTF_MeasureString(font.font, string.data + cursor_character, string.size - cursor_character, area.w, nullptr, &cursor_character_this_line);

                cursor_character += cursor_character_this_line;
            }
        }

        size_t last_line_character = 0;
        TTF_MeasureString(font.font, string.data + cursor_character, string.size - cursor_character, position.x, &pixel_x, &last_line_character);

        if (cursor_character + last_line_character < string.size)
        {
            int next_pixel_x = 0;

            TTF_MeasureString(font.font, string.data + cursor_character, last_line_character + 1, area.w, &next_pixel_x, NULL);

            if (position.x > (pixel_x + next_pixel_x) / 2)
            {
                last_line_character += 1;
                pixel_x = next_pixel_x;
            }
        }

        cursor_character += last_line_character;

        m_cursor_line = cursor_line;
        m_cursor_pixel_x = pixel_x;
        m_cursor_pixel_y = pixel_y;

        return cursor_character;
    }

    bool Text_Field::render_text_field_texture(RenderContext& render, Font font, bolt::Color color, bool wrapped)
    {
        render.destroy_texture(m_texture);  // old texture
        m_texture = {};

        String str = get_string();
        if (str.size == 0)
        {
            return true;
        }

        const SDL_Color text_color = {color.r, color.g, color.b, color.a};
        SDL_Surface* text_surface;

        if (wrapped) {
            text_surface = TTF_RenderText_Solid_Wrapped(font.font, str.data, str.size, text_color, m_area.w);
        } else {
            text_surface = TTF_RenderText_Solid(font.font, str.data, str.size, text_color);
        }

        if (!text_surface)
        {
            return false;
        }

        Texture handle = {};
        // @todo
        // handle =  render.create_texture();
        SDL_DestroySurface(text_surface);

        if (!handle.is_valid())
        {
            return false;
        }

        GPUTexture texture = render.get_texture(handle);
        int line_skip = TTF_GetFontLineSkip(font.font);
        int line_count = (wrapped) ? MAX(1, (int)(texture.height / line_skip)) : (1);

        calculate_cursor_from_selection(str, font, wrapped);

        m_line_count = line_count;
        m_texture = handle;
        m_font_size = font.size;

        return true;
    }

    void Text_Field::insert_tab(int tab_width)
    {
        if (tab_width > 16)
        {
            tab_width = 16;
            log_warning("Tab width set to larger than 16");
        }

        char buffer[16] = {};
        for (int i = 0; i < tab_width; i++)
        {
            buffer[i] = ' ';
        }

        delete_text();
        m_buffer.append(String(buffer, tab_width), m_cursor);

        m_cursor += tab_width;
        m_selection_point = m_cursor;
    }

    void Text_Field::insert_line()
    {
        delete_text();
        m_buffer.append(String("\n"), m_cursor);

        m_cursor += 1;
        m_selection_point = m_cursor;
    }

    bolt::Rectangle ResizeInfo::calculate_new_area(bolt::vec2 mouse_position, int min, int max) const
    {
        bolt::Rectangle area = initialArea;
        bolt::vec2 p = area.get_point_at_direction(direction);
        bolt::vec2 d = mouse_position - p;

        if (direction & bolt::DirEast)
        {
            area.x += d.x / 2;
            area.w += d.x;
        }
        else if (direction & bolt::DirWest)
        {
            area.x += d.x / 2;
            area.w -= d.x;
        }

        if (direction & bolt::DirNorth)
        {
            area.y += d.y / 2;
            area.h += d.y;
        }
        else if (direction & bolt::DirSouth)
        {
            area.y += d.y / 2;
            area.h -= d.y;
        }

        area.w = bolt::clamp(min, max, area.w);
        area.h = bolt::clamp(min, max, area.h);

        return area;
    }

    void UiState::reinit_text(RenderContext& render, Font font)
    {
        for (auto& lbl : label) {
            render.destroy_texture(lbl.text.texture);
            lbl.text = create_text(render, lbl.text.string, font, lbl.text.color);
        }

        for (auto& but : button) {
            render.destroy_texture(but.text.texture);
            but.text = create_text(render, but.text.string, font, but.text.color);
        }

        for (auto& drop : drop_down) {
            for (auto& e : drop.options)
            {
                render.destroy_texture(e.label.texture);
                e.label = create_text(render, e.label.string, font, e.label.color);
            }

            render.destroy_texture(drop.title.texture);
            drop.title = create_text(render, drop.title.string, font, drop.title.color);
        }

        for (auto& vp : value_panel)
        {
            for (auto& tab : vp.tabs)
            {
                for (auto& field : tab.fields)
                {
                    render.destroy_texture(field.name.texture);
                    field.name = create_text(render, field.name.string, font, field.name.color);
                }
            }
        }
    }

    bool UiState::doing_resize() const
    {
        for (auto& e : editor)
        {
            if (e.resize.resize)
            {
                return true;
            }
        }

        for (auto& p : panel)
        {
            if (p.resize.resize)
            {
                return true;
            }
        }

        return false;
    }

    DragInfo* UiState::get_drag_info()
    {
        for (auto& e : editor)
        {
            if (e.drag.drag)
            {
                return &e.drag;
            }
        }

        for (auto& p : panel)
        {
            if (p.drag.drag)
            {
                return &p.drag;
            }
        }

        return nullptr;
    }

    void UiState::update_state(bolt::vec2 window_size, RenderContext& render, const AssetCatalog& catalog) {
        float y_factor = window_size.y / assumed_window_size.y;
        float x_factor = window_size.x / assumed_window_size.x;

        for (auto& ed : editor) {
            ed.rescale(bolt::vec2(x_factor, y_factor), render, catalog);
        }

        for (auto& field : text_field) {
            Font font = catalog.get_font(field.fontId);

            field.m_area.x *= x_factor;
            field.m_area.y *= y_factor;
            field.m_area.w *= x_factor;
            field.m_area.h *= y_factor;
            field.render_text_field_texture(render, font, field.text_color, true);
        }

        for (auto& drop : drop_down) {
            drop.pos.x *= x_factor;
            drop.pos.y *= y_factor;
            drop.scale.x *= x_factor;
            drop.scale.y *= y_factor;
        }

        for (auto& but : button) {
            but.position.x *= x_factor;
            but.position.y *= y_factor;
            but.scale.x *= x_factor;
            but.scale.y *= y_factor;
        }

        for (auto& img : image_button) {
            img.position.x *= x_factor;
            img.position.y *= y_factor;
            img.scale.x *= x_factor;
            img.scale.y *= y_factor;
        }

        for (auto& lbl : label) {
            lbl.position.x *= x_factor;
            lbl.position.y *= y_factor;
            lbl.scale.x *= x_factor;
            lbl.scale.y *= y_factor;
        }

        for (auto& ds : discrete_slider)
        {
            ds.position.x *= x_factor;
            ds.position.y *= y_factor;
            ds.element_scale.x *= x_factor;
            ds.element_scale.y *= y_factor;
            ds.element_gap *= ds.vertical ? y_factor : x_factor;
        }

        for (auto& p : panel)
        {
            p.area.x *= x_factor;
            p.area.y *= y_factor;
            p.area.w *= x_factor;
            p.area.h *= y_factor;
        }

        for (auto& vp : value_panel)
        {
            vp.area.x *= x_factor;
            vp.area.y *= y_factor;
            vp.area.w *= x_factor;
            vp.area.h *= y_factor;
            vp.fieldSize *= direction_is_horizontal(vp.direction) ? y_factor : x_factor;
            vp.tabHeaderSize *= direction_is_horizontal(vp.direction) ? y_factor : x_factor;
        }

        assumed_window_size = window_size;
    }

    bool load_font(Font* font, String_Builder& path, String font_folder, String font_file, float size)
    {
        path.append(font_folder);
        path.append(make_string(PathSeparator));

        path.append(font_file);

        TTF_Font* ttf_font = TTF_OpenFont(path.c_string(), size);

        bool success = load_font_file(font, path.c_string(), size);

        path.remove(font_folder.size + 1 + font_file.size);

        return success;
    }

    bool load_font_file(Font* font, const char* path, float size)
    {
        TTF_Font* ttf_font = TTF_OpenFont(path, size);
        if (!ttf_font)
        {
            fprintf(stderr, "Could not load font %s\n", path);
            fprintf(stderr, "%s\n", SDL_GetError());
            return false;
        }

        font->font = ttf_font;
        font->size = size;

        return true;
    }

    void TextEditor::rescale(bolt::vec2 scale, RenderContext& render, const AssetCatalog& catalog)
    {
        Font font = catalog.get_font(field.fontId);

        title_height *= scale.y;
        if (title_texture.is_valid()) {
            render.destroy_texture(title_texture);
            title_texture = render_text(render, name.to_string(), font, title_color);
        }

        field.m_area.x *= scale.x;
        field.m_area.y *= scale.y;
        field.m_area.w *= scale.x;
        field.m_area.h *= scale.y;
        field.render_text_field_texture(render, font, field.text_color, true);
    }

    UiState::~UiState()
    {
        for (auto& dd : drop_down) {
            dd.reset();
        }

        editor.reset();
        text_field.reset();
        drop_down.reset();
        button.reset();
        image_button.reset();
        label.reset();
        value_panel.reset();
        discrete_slider.reset();
        button_group.reset();

        for (auto& l : label)
        {
            l.text.clear();
        }
    }

    Text_Field* UiState::get_selected_text_field()
    {
        if (!(text_input_target.flags & TEXT_INPUT_TARGET_IS_VALID)) {
            return nullptr;
        }
        else if (text_input_target.flags & TEXT_INPUT_TARGET_IS_EDITOR) {
            return &editor.get_ref(text_input_target.index).field;
        }
        else {
            return text_field.get_ptr(text_input_target.index);
        }
    }

    TextEditor* UiState::get_editor(UiElementId id)
    {
        for (auto& element : editor) {
            if (element.field.id == id) {
                return &element;
            }
        }

        return nullptr;
    }

    Text_Field* UiState::get_text_field(UiElementId id) {
        for (auto& element : text_field)
        {
            if (element.id == id)
            {
                return &element;
            }
        }

        return nullptr;
    }

    Drop_Down_List* UiState::get_drop_down(UiElementId id) {
        for (auto& element : drop_down)
        {
            if (element.id == id)
            {
                return &element;
            }
        }

        return nullptr;
    }

    TextButton* UiState::get_button(UiElementId id) {
        for (auto& element : button)
        {
            if (element.id == id)
            {
                return &element;
            }
        }

        return nullptr;
    }

    ImageButton* UiState::get_image_button(UiElementId id) {
        for (auto& element : image_button)
        {
            if (element.id == id)
            {
                return &element;
            }
        }

        return nullptr;
    }

    Panel* UiState::get_panel(UiElementId id)
    {
        for (auto& element : panel)
        {
            if (element.id == id)
            {
                return &element;
            }
        }

        return nullptr;
    }

    Label* UiState::get_label(UiElementId id) {
        for (auto& element : label)
        {
            if (element.id == id)
            {
                return &element;
            }
        }

        return nullptr;
    }

    ValuePanel* UiState::get_value_panel(UiElementId id)
    {
        for (auto& element : value_panel)
        {
            if (element.id == id)
            {
                return &element;
            }
        }

        return nullptr;
    }

    DiscreteSlider* UiState::get_discrete_slider(UiElementId id)
    {
        for (auto& element : discrete_slider)
        {
            if (element.id == id)
            {
                return &element;
            }
        }

        return nullptr;
    }

    TextButton* UiState::get_button_on_position(bolt::vec2 v)
    {
        for (auto& b : button)
        {
            if (Rectangle(b.position, b.scale).contains_centered(v))
            {
                return &b;
            }
        }

        return NULL;
    }

    bolt::Rectangle Panel::get_title_area() const
    {
        return bolt::Rectangle(area.x, area.y - (area.h + title_height) / 2, area.w, title_height);
    }

    bolt::Rectangle Panel::get_icon_area(int index) const {
        ASSERT(index < tabs.get(activeTab).icons.size());

        float length_per_icon = iconSize + iconMargin;
        int rowCount = bolt::max(area.h / length_per_icon, 1);
        int row = index % rowCount;
        int column = index / rowCount;
        return bolt::Rectangle(area.get_top_left() + bolt::vec2(column, row) * length_per_icon, bolt::vec2(iconSize));
    }

    bolt::Rectangle Panel::get_tab_header_area(int index) const {
        ASSERT(index < tabs.size());

        int rowCount = bolt::max(area.h / (tabHeaderSize * 2), 1);
        int row = index % rowCount;
        int column = index / rowCount;
        return bolt::Rectangle(area.x + area.w / 2 + tabHeaderSize / 2 + column * tabHeaderSize,
                         area.y - area.h / 2 + tabHeaderSize / 2 + row * tabHeaderSize * 2,
                         tabHeaderSize, tabHeaderSize);
    }

    ValuePanelTab& ValuePanel::get_active_tab() const
    {
        return tabs.get_ref(activeTab);
    }

    void ValuePanel::switch_tabs(UiState& ui, int tabIndex)
    {
        if (!tabs.in_bounds(tabIndex))
        {
            panic("Invalid value panel tab index to switch");
        }

        ValuePanelTab& active = get_active_tab();

        for (auto& field : active.fields)
        {
            switch (field.type)
            {
                case ValueInteger:  // fallthrough
                case ValueNumber:   // fallthrough
                case ValueString:
                {
                    ui.text_field.get_ref(field.ui_element).info.active = false;
                    break;
                }
                case ValueButton:
                {
                    // nothing
                    break;
                }
                case ValueLabel: break;
                case ValueSelection:
                {
                    ui.button_group.get_ref(field.ui_element).info.active = false;
                    break;
                }
            }
        }

        activeTab = tabIndex;
    }

    bolt::Rectangle ValuePanel::get_field_title_area(RenderContext& render, int tabIndex, int fieldIndex) const
    {
        ValuePanelTab& tab = tabs.get_ref(tabIndex);
        ValueField& field = tab.fields.get_ref(fieldIndex);

        GPUTexture tex = render.get_texture(field.name.texture);
        bolt::vec2 text_scale = { float(tex.width), float(tex.height) };
        float factor = fieldSize / text_scale.y;
        text_scale.x *= factor;
        text_scale.y = fieldSize;
        bolt::vec2 text_position (area.x, area.y - area.h / 2 + text_scale.y / 2);
        return bolt::Rectangle(text_position, text_scale);
    }

    bolt::Rectangle ValuePanel::get_field_area(int tabIndex, int fieldIndex, const UiState* ui) const
    {
        ValuePanelTab& tab = tabs.get_ref(tabIndex);
        ValueField& field = tab.fields.get_ref(fieldIndex);

        float width = get_field_width();

        bolt::vec2 top_left = area.get_top_left();

        switch (field.type)
        {
            case ValueInteger: {
                // fallthrough
            }
            case ValueNumber: {
                // fallthrough
            }
            case ValueString: {
                Text_Field& text_field = ui->text_field.get_ref(field.ui_element);
                int line_count = text_field.m_line_count;
                float font_size = text_field.m_font_size;
                float tf_height = (line_count == 0) ? font_size : font_size * line_count;
                bolt::vec2 tf_scale = bolt::vec2(width, tf_height);
                bolt::vec2 tf_pos = bolt::vec2(area.x, top_left.y + tf_height / 2);
                return bolt::Rectangle(tf_pos, tf_scale);
            }
            case ValueSelection: {
                ButtonGroup& group = ui->button_group.get_ref(field.ui_element);
                bolt::vec2 scale = bolt::vec2(width, group.button_scale.y * group.buttons.size());
                bolt::vec2 position = bolt::vec2(area.x, top_left.y + group.scale.y / 2);
                return bolt::Rectangle(position, scale);
            }
            case ValueLabel: // fallthrough
            case ValueButton: {
                return bolt::Rectangle();
            }
            default: {
                return bolt::Rectangle();
            }
        }
    }

    bolt::Rectangle ValuePanel::get_tab_header_area(int index) const
    {
        ASSERT(index < tabs.size());

        if (direction & bolt::DirWest || direction & bolt::DirEast)
        {
            int rowCount = bolt::max(area.h / (tabHeaderSize * 2), 1);
            int row = index % rowCount;
            int column = index / rowCount;
            float x = area.x + area.w / 2 * (direction & bolt::DirEast ? 1 : -1) + (tabHeaderSize / 2 + column * tabHeaderSize) * (direction & bolt::DirEast ? 1 : -1);
            float y = area.y - area.h / 2 + tabHeaderSize / 2 + row * tabHeaderSize * 2;
            return bolt::Rectangle(x, y,
                             tabHeaderSize, tabHeaderSize);
        }
        else if (direction & bolt::DirNorth || direction & bolt::DirSouth)
        {
            int columnCount = bolt::max(area.w / (tabHeaderSize * 2), 1);
            int column = index % columnCount;
            int row = index / columnCount;
            float x = area.x + tabHeaderSize / 2 + column * tabHeaderSize * 2;
            float y = area.y + (direction & bolt::DirSouth ? area.h : 0) + (tabHeaderSize / 2 + row * tabHeaderSize) * (direction & bolt::DirSouth ? 1 : -1);
            return bolt::Rectangle(x, y,
                             tabHeaderSize, tabHeaderSize);
        }
        else {
            return bolt::Rectangle();
        }
    }

    bolt::Rectangle DiscreteSlider::get_bounds() const
    {
        float elem = vertical ? element_scale.y : element_scale.x;
        float long_axis = element_count * (elem + element_gap);
        bolt::vec2 scale = vertical ? bolt::vec2(element_scale.x, long_axis) : bolt::vec2(long_axis, element_scale.y);
        return bolt::Rectangle(position - scale / 2, scale);
    }

    bolt::vec2 DiscreteSlider::get_start() const
    {
        float elem = vertical ? element_scale.y + element_gap : element_scale.x + element_gap;
        bolt::vec2 step = vertical ? bolt::vec2(0, elem) : bolt::vec2(elem, 0);
        float long_axis = element_count * elem;
        bolt::vec2 offset = vertical ? bolt::vec2(0, long_axis / 2) : bolt::vec2(long_axis / 2, 0);
        return position - offset + step / 2;
    }

    bolt::vec2 DiscreteSlider::get_step() const
    {
        float elem = vertical ? element_scale.y + element_gap : element_scale.x + element_gap;
        return vertical ? bolt::vec2(0, elem) : bolt::vec2(elem, 0);
    }

    bolt::vec2 DiscreteSlider::get_button_scale() const
    {
        bolt::vec2 extraButtonSpace = vertical ? bolt::vec2(0, element_gap) : bolt::vec2(element_gap, 0);
        return element_scale + extraButtonSpace;
    }

    void draw_ui_state(RenderContext* render, UiState* state)
    {
        for (TextEditor& editor : state->editor)
        {
            render_text_editor(render, editor);
        }

        for (Text_Field& field : state->text_field)
        {
            if (field.info.visible)
            {
                render_text_field(render, field);
            }
        }

        for (const Drop_Down_List& list : state->drop_down)
        {
            render_dropdown(render, list);
        }

        for (const TextButton& button : state->button)
        {
            if (button.info.visible)
            {
                render_text_button(render, button);
            }
        }

        for (const ImageButton& button : state->image_button)
        {
            if (button.info.visible)
            {
                render_image_button(render, button);
            }
        }

        for (const Label& label : state->label)
        {
            render_label(render, label);
        }

        for (const DiscreteSlider& slider : state->discrete_slider)
        {
            render_discrete_slider(render, slider);
        }

        for (const Panel& panel : state->panel)
        {
            render_panel(render, panel);
        }

        for (const ValuePanel& panel : state->value_panel)
        {
            render_value_panel(render, state, panel);
        }

        for (const ButtonGroup& group : state->button_group)
        {
            if (group.info.visible)
            {
                render_button_group(render, group);
            }
        }

        GPUTexture tex = render->get_texture(state->hoverText.text.texture);
    	float hoverWidth = tex.width;
    	float hoverHeight = tex.height;
        // @todo
    }

    void render_rectangle_outline(RenderContext* render, bolt::Rectangle rect, bolt::Color color, bool center)
    {
    }

    void render_text_button(RenderContext* render, const TextButton& button)
    {
        if (!button.text.draw_id.is_valid()) return;
        Draw info = bolt::make_draw_info(button.position.v3(0), button.scale);

        draw_quad(render, button.position, button.scale, 0, button.background);
        draw(*render, info, button.text.draw_id);
    }

    void render_image_button(RenderContext* render, const ImageButton& button)
    {
    }

    void render_label(RenderContext* render, const Label& label)
    {
    }

    void render_discrete_slider(RenderContext* render, const DiscreteSlider& slider)
    {
    /*
        bolt::vec2 start = slider.get_start();
        bolt::vec2 step = slider.get_step();

        bolt::Rectangle area = slider.get_bounds();
        render_rectangle_outline(area, slider.outlineColor, false);

        for (int i = 0; i < slider.element_count; i++)
        {
            bolt::Rectangle area (start + i * step, slider.element_scale);
            float t = float (i) / slider.element_count;
            bolt::Colorf color = i <= slider.selected ? bolt::mixColors(slider.startColor, slider.endColor, t) : slider.inactiveColor;

            if (slider.texture.texture)
            {
                render_texture_with_tint(render, area, slider.texture, color, true);
            }
            else
            {
                render_rectangle(area, bolt::Color(color));
            }

            render_rectangle_outline(area, bolt::Color(slider.buttonColor));
        }
    */
    }

    void render_slider(RenderContext* render, bolt::Rectangle area, bolt::vec2 knob_scale, float value, bolt::Color slider_color, bolt::Color knob_color, const Text& text)
    {
    /*
        float slider_knob_width = area.w * knob_scale.x;
        float slider_knob_height = area.h * knob_scale.y;

        SDL_SetRenderDrawColor(render.renderer, COLOR_ARG(slider_color));
        SDL_FRect slider = { area.x, area.y, area.w, area.h };
        SDL_RenderFillRect(render.renderer, &slider);
        float percentage = value;
        SDL_SetRenderDrawColor(render.renderer, COLOR_ARG(knob_color));
        SDL_FRect slider_knob = {
            slider.x - (slider_knob_width / 2) + (slider.w * percentage), slider.y + slider.h / 2 - slider_knob_height / 2,
            slider_knob_width, slider_knob_height
        };
        SDL_RenderFillRect(render.renderer, &slider_knob);

        // text
        {
            const int margin = 10;
            render_text_scale(render, text,
                bolt::vec2(slider.x + slider.w / 2, slider.y + slider.h * 2 + margin), bolt::vec2(0.6, 0.6));
        }
    */
    }

    void render_panel(RenderContext* render, const Panel& panel)
    {
    /*
        render_rectangle(panel.get_title_area(), panel.title_bar_color);

        auto& tab = panel.tabs.get_ref(panel.activeTab);
        render_rectangle(panel.area, tab.color);

        const float margin = 16;
        const float iconSize = 32;
        for (int i = 0; i < tab.icons.size(); i++) {
            bolt::Rectangle area = panel.get_icon_area(i);
            render_textured_rectangle(render, area, tab.icons.get(i).icon.texture, tab.icons.get(i).icon.background, true, false);
        }

        for (int i = 0; i < panel.tabs.size(); i++) {
            bolt::Rectangle area = panel.get_tab_header_area(i);
            render_textured_rectangle(render, area, panel.tabs.get(i).tabIcon.texture, panel.tabs.get(i).tabIcon.background, true);
        }
    */
    }

    void render_value_panel(RenderContext* render, const UiState* ui, const ValuePanel& panel)
    {
    /*
        auto& tab = panel.tabs.get_ref(panel.activeTab);
        render_rectangle(panel.area, tab.color, true);

        float height = 0;
        for (int i = 0; i < tab.fields.size(); i++)
        {
            ValueField& value = tab.fields[i];

            bolt::Rectangle text_area = panel.get_field_title_area(panel.activeTab, i);
            text_area.y += height;
            height += text_area.h;

            render_texture(render, text_area, value.name.texture, true);

            bolt::Rectangle area = panel.get_field_area(panel.activeTab, i, &ui);
            area.y += height;

            switch (value.type)
            {
                case ValueInteger: {
                    // fallthrough
                }
                case ValueNumber: {
                    // fallthrough
                }
                case ValueString: {
                    Text_Field& text_field = ui.text_field.get_ref(value.ui_element);
                    int line_count = text_field.m_line_count;

                    text_field.m_area = area;

                    if (line_count == 0)
                    {
                        render_rectangle(area, text_field.background);
                    }
                    else {
                        render_text_field(text_field);
                    }

                    height += area.h;
                    break;
                }
                case ValueLabel: { break; } //nothing extra to display
                case ValueSelection: {
                    ButtonGroup& group = ui.button_group.get_ref(value.ui_element);
                    group.position = bolt::vec2(area.x, area.y);
                    group.scale = bolt::vec2(area.w, area.h);
                    render_button_group(group);

                    height += group.scale.y;
                    break;
                }
                case ValueButton: {
                    render_rectangle_outline(text_area, bolt::Color(0x99, 0x55, 0x66));
                    break;
                }
            }

            height += tab.field_margin;
        }

        if (panel.showTabs && panel.tabs.size() > 1)
        {
            for (int i = 0; i < panel.tabs.size(); i++) {
                bolt::Rectangle area = panel.get_tab_header_area(i);
                render_textured_rectangle(render, area, panel.tabs.get(i).tabIcon.texture, panel.tabs.get(i).tabIcon.background, true);
            }
        }
    */
    }

    void render_button_group(RenderContext* render, const ButtonGroup& group)
    {
    /*
        render_rectangle(bolt::Rectangle(group.position, group.scale), group.background);
        bolt::vec2 top_left = group.position - group.scale / 2;
        int numColumns = std::floor(group.scale.x / group.button_scale.x);
        int row = 0;
        int column = 0;
        for (auto& texture : group.buttons)
        {
            draw_texture(render, bolt::Rectangle(top_left + bolt::vec2(column * group.button_scale.x, row * group.button_scale.y) + group.button_scale / 2, group.button_scale), texture);
            column += 1;
            row = (column == numColumns) ? row + 1 : row;
        }
    */
    }

    void render_text_editor(RenderContext* render, TextEditor& editor)
    {
    /*
        bolt::Rectangle text_area = editor.field.m_area;
        bolt::Rectangle title_area = editor.get_title_area();
        render_textured_rectangle(render, title_area, editor.title_texture, editor.title_bar_color);

        bolt::Rectangle area = editor.get_title_area();
        bolt::vec2 iconPos = area.get_position() + bolt::vec2(area.get_scale().x / 2, 0);
        bolt::vec2 iconScale = bolt::vec2(editor.title_height, editor.title_height);

        bolt::Color clicked_background = bolt::Color(0xAA, 0x55, 0x33);
        render_textured_rectangle(render, editor.get_icon1_area(), editor.icon1.texture, (editor.clicked_icon == 1) ? clicked_background : editor.icon1.background, true);
        render_textured_rectangle(render, editor.get_icon2_area(), editor.icon2.texture, (editor.clicked_icon == 2) ? clicked_background : editor.icon2.background, true);
        render_textured_rectangle(render, editor.get_icon3_area(), editor.icon3.texture, (editor.clicked_icon == 3) ? clicked_background : editor.icon3.background, true);

        render_text_field(editor.field);
    */
    }

    void render_text_field(RenderContext* render, Text_Field& text_field)
    {
    /*
        bolt::Rectangle area = text_field.m_area;
        render_rectangle(area, text_field.background);

        SDL_Texture* text_texture = text_field.m_texture;

        Font font = catalog.get_font(text_field.fontId);

        if (text_texture)
        {
            bolt::vec2 top_left = area.get_top_left();
            bolt::vec2 text_scale = {};
            SDL_GetTextureSize(text_texture, &text_scale.x, &text_scale.y);

            int line_count = text_field.m_line_count;
            float font_size = text_field.m_font_size;

            int line_skip = TTF_GetFontLineSkip(font.font);

            SDL_Rect clip = {
                int(area.x - area.w / 2),
                int(area.y - area.h / 2),
                int(area.w),
                int(area.h)
            };
            SDL_SetRenderClipRect(render.renderer, &clip);

            draw_texture(render, bolt::Rectangle(top_left, text_scale), text_texture);

            SDL_SetRenderClipRect(render.renderer, nullptr);

            if (doing_text_input)
            {
                String string = text_field.get_string();

                bolt::Colorf highlightColor (0.2, 0.2, 0.6, 0.5);

                // selected area
                CursorScreenPosition cursorPos = text_field.get_cursor_from_selection(text_field.m_selection_point, string, font, true);
                int lineCount = std::abs(text_field.m_cursor_line - cursorPos.line);
                if (lineCount == 0)
                {
                    float width = std::fabsf(text_field.m_cursor_pixel_x - cursorPos.pixel_x);
                    int pixelX = bolt::min(text_field.m_cursor_pixel_x, cursorPos.pixel_x);
                    bolt::Rectangle area = {
                        top_left.x + pixelX, top_left.y + cursorPos.pixel_y,
                        width, float(line_skip)
                    };
                    render_rectangle(area, highlightColor, false);
                }
                else
                {
                    CursorScreenPosition start;
                    CursorScreenPosition end;
                    if (text_field.m_cursor_line > cursorPos.line)
                    {
                        start = cursorPos;
                        end = { text_field.m_cursor_line, text_field.m_cursor_pixel_x, text_field.m_cursor_pixel_y };
                    }
                    else
                    {
                        start = { text_field.m_cursor_line, text_field.m_cursor_pixel_x, text_field.m_cursor_pixel_y };
                        end = cursorPos;
                    }

                    render_rectangle(bolt::Rectangle(top_left.x + start.pixel_x, top_left.y + start.line * line_skip, area.w - start.pixel_x, line_skip), highlightColor, false);
                    for (int i = start.line + 1; i < end.line; i++)
                    {
                        log_info("%d", i);
                        render_rectangle(bolt::Rectangle(top_left.x, top_left.y + i * line_skip, area.w, line_skip), highlightColor, false);
                    }
                    render_rectangle(bolt::Rectangle(top_left.x, top_left.y +  end.line * line_skip, end.pixel_x, line_skip), highlightColor, false);
                }

                // cursor
                float cursor_width = 5;
                render_rectangle(
                    bolt::Rectangle(bolt::vec2(top_left.x + text_field.m_cursor_pixel_x - cursor_width / 2,
                                                top_left.y + text_field.m_cursor_pixel_y + font_size / 2),
                                    bolt::vec2(cursor_width, font_size)),
                                    TextCursorColor);
            }
        }
    */
    }

    void render_dropdown(RenderContext* render, const Drop_Down_List& list)
    {
    /*
        SDL_SetRenderDrawColor(render.renderer, COLOR_ARG(list.title_color));

        SDL_FRect header_area = {
            list.pos.x - list.scale.x/2, list.pos.y - list.scale.y / 2,
            list.scale.x, list.scale.y
        };
        SDL_RenderFillRect(render.renderer, &header_area);
        Text title_text = list.selected == DROP_DOWN_LIST_SELECTED_SENTINEL ? list.title : list.get_option_text(list.selected);
        render_text_size(render.renderer, title_text,
            bolt::vec2(header_area.x + header_area.w / 2, header_area.y + header_area.h / 2), bolt::vec2(header_area.w, header_area.h));

        if (list.open) {
            SDL_SetRenderDrawColor(render.renderer, COLOR_ARG(list.option_color));

            for (int i = 0; i < list.options.size(); i++) {
                SDL_FRect area = header_area;
                area.y += area.h * (i + 1);
                SDL_RenderFillRect(render.renderer, &area);
                render_text_size(render.renderer, list.get_option_text(i),
                    bolt::vec2(area.x + area.w/2, area.y + area.h/2), bolt::vec2(area.w, area.h));
            }
        }
    */
    }

} // namespace
