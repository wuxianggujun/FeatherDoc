auto last_block_paragraph(pugi::xml_node container) -> pugi::xml_node {
    pugi::xml_node paragraph;
    for (auto child = container.first_child(); child != pugi::xml_node{};
         child = child.next_sibling()) {
        if (std::string_view{child.name()} == "w:p") {
            paragraph = child;
        } else if (child.type() == pugi::node_element &&
                   std::string_view{child.name()} != "w:sectPr") {
            paragraph = {};
        }
    }

    return paragraph;
}

auto paragraph_is_effectively_empty(pugi::xml_node paragraph) -> bool {
    if (paragraph == pugi::xml_node{} ||
        std::string_view{paragraph.name()} != "w:p") {
        return false;
    }

    for (auto child = paragraph.first_child(); child != pugi::xml_node{};
         child = child.next_sibling()) {
        if (std::string_view{child.name()} != "w:pPr") {
            return false;
        }
    }

    return true;
}

// A field may reuse an empty paragraph. Keep its properties on failure.
class field_append_guard {
public:
    explicit field_append_guard(pugi::xml_node container, bool reuse = true) {
        const auto last = last_block_paragraph(container);
        created = !reuse || !paragraph_is_effectively_empty(last);
        paragraph = created ? featherdoc::detail::append_paragraph_node(container)
                            : last;
        boundary = paragraph.last_child();
    }
    field_append_guard(const field_append_guard &) = delete;
    field_append_guard &operator=(const field_append_guard &) = delete;
    ~field_append_guard() {
        if (!paragraph) {
            return;
        }
        if (created) {
            (void)paragraph.parent().remove_child(paragraph);
        } else {
            while (paragraph.last_child() != boundary) {
                (void)paragraph.remove_child(paragraph.last_child());
            }
        }
    }
    auto node() const -> pugi::xml_node { return paragraph; }
    void commit() noexcept { paragraph = {}; }

private:
    pugi::xml_node paragraph;
    pugi::xml_node boundary;
    bool created{};
};

auto append_field_result_run(pugi::xml_node field, std::string_view result_text)
    -> bool {
    if (field == pugi::xml_node{}) {
        return false;
    }

    auto run = featherdoc::detail::checked_append_xml_element(field, "w:r");
    if (run == pugi::xml_node{}) {
        return false;
    }

    auto run_properties = featherdoc::detail::checked_append_xml_element(run, "w:rPr");
    if (run_properties == pugi::xml_node{}) {
        return false;
    }
    if (featherdoc::detail::checked_append_xml_element(run_properties, "w:noProof") == pugi::xml_node{}) {
        return false;
    }

    if (result_text.empty()) {
        return true;
    }

    return featherdoc::detail::append_run_text_content(run, result_text);
}

bool set_simple_field_on_off_attribute(pugi::xml_node field,
                                       const char *attribute_name,
                                       bool enabled) {
    if (!enabled) {
        return true;
    }

    return featherdoc::detail::checked_set_xml_attribute_value(
        field, attribute_name, "true");
}

bool apply_simple_field_state(pugi::xml_node field,
                              featherdoc::field_state_options state) {
    return set_simple_field_on_off_attribute(field, "w:dirty", state.dirty) &&
           set_simple_field_on_off_attribute(field, "w:fldLock", state.locked);
}

auto append_complex_field_char_run(pugi::xml_node paragraph,
                                   const char *field_char_type,
                                   featherdoc::field_state_options state = {},
                                   bool apply_state = false) -> bool {
    if (paragraph == pugi::xml_node{}) {
        return false;
    }

    auto run = featherdoc::detail::checked_append_xml_element(paragraph, "w:r");
    if (run == pugi::xml_node{}) {
        return false;
    }

    auto field_char = featherdoc::detail::checked_append_xml_element(run, "w:fldChar");
    if (field_char == pugi::xml_node{}) {
        return false;
    }

    if (!featherdoc::detail::checked_append_xml_attribute(
            field_char, "w:fldCharType", field_char_type)) {
        return false;
    }

    return !apply_state || apply_simple_field_state(field_char, state);
}

auto append_complex_field_instruction_run(pugi::xml_node paragraph,
                                          std::string_view instruction) -> bool {
    if (paragraph == pugi::xml_node{} || instruction.empty()) {
        return paragraph != pugi::xml_node{};
    }

    auto run = featherdoc::detail::checked_append_xml_element(paragraph, "w:r");
    if (run == pugi::xml_node{}) {
        return false;
    }

    auto instruction_text = featherdoc::detail::checked_append_xml_element(run, "w:instrText");
    if (instruction_text == pugi::xml_node{}) {
        return false;
    }

    if (!featherdoc::detail::checked_append_xml_attribute(
            instruction_text, "xml:space", "preserve")) {
        return false;
    }

    return instruction_text.text().set(instruction.data(), instruction.size());
}

auto append_complex_field_result_run(pugi::xml_node paragraph,
                                     std::string_view result_text) -> bool {
    if (paragraph == pugi::xml_node{}) {
        return false;
    }
    if (result_text.empty()) {
        return true;
    }

    auto run = featherdoc::detail::checked_append_xml_element(paragraph, "w:r");
    if (run == pugi::xml_node{}) {
        return false;
    }

    auto run_properties = featherdoc::detail::checked_append_xml_element(run, "w:rPr");
    if (run_properties == pugi::xml_node{} ||
        featherdoc::detail::checked_append_xml_element(run_properties, "w:noProof") == pugi::xml_node{}) {
        return false;
    }

    return featherdoc::detail::append_run_text_content(run, result_text);
}

auto append_simple_field_run(pugi::xml_node paragraph,
                             std::string_view instruction,
                             std::string_view result_text,
                             featherdoc::field_state_options state) -> bool {
    if (paragraph == pugi::xml_node{}) {
        return false;
    }

    auto field = featherdoc::detail::checked_append_xml_element(paragraph, "w:fldSimple");
    if (field == pugi::xml_node{}) {
        return false;
    }

    if (!featherdoc::detail::checked_append_xml_attribute(
            field, "w:instr", instruction)) {
        return false;
    }
    if (!apply_simple_field_state(field, state)) {
        return false;
    }

    return append_field_result_run(field, result_text);
}

auto trimmed_field_instruction(std::string_view instruction) -> std::string_view {
    auto begin = instruction.begin();
    auto end = instruction.end();
    while (begin != end &&
           std::isspace(static_cast<unsigned char>(*begin)) != 0) {
        ++begin;
    }
    while (begin != end &&
           std::isspace(static_cast<unsigned char>(*(end - 1))) != 0) {
        --end;
    }
    return {begin, end};
}

auto fragment_contains_instruction(
    const featherdoc::complex_field_instruction_fragment &fragment) -> bool {
    if (fragment.kind ==
        featherdoc::complex_field_instruction_fragment_kind::nested_field) {
        return !trimmed_field_instruction(fragment.instruction).empty();
    }
    return !trimmed_field_instruction(fragment.text).empty();
}

auto append_complex_field_sequence(
    pugi::xml_node paragraph,
    std::span<const featherdoc::complex_field_instruction_fragment> fragments,
    std::string_view result_text, featherdoc::field_state_options state) -> bool;

auto append_complex_field_instruction_fragment(
    pugi::xml_node paragraph,
    const featherdoc::complex_field_instruction_fragment &fragment) -> bool {
    if (fragment.kind ==
        featherdoc::complex_field_instruction_fragment_kind::nested_field) {
        featherdoc::complex_field_instruction_fragment nested_text;
        nested_text.kind = featherdoc::complex_field_instruction_fragment_kind::text;
        nested_text.text = fragment.instruction;
        const std::array<featherdoc::complex_field_instruction_fragment, 1U>
            nested_fragments{nested_text};
        return append_complex_field_sequence(
            paragraph, std::span<const featherdoc::complex_field_instruction_fragment>{
                           nested_fragments.data(), nested_fragments.size()},
            fragment.result_text, fragment.state);
    }

    return append_complex_field_instruction_run(paragraph, fragment.text);
}

auto append_complex_field_sequence(
    pugi::xml_node paragraph,
    std::span<const featherdoc::complex_field_instruction_fragment> fragments,
    std::string_view result_text, featherdoc::field_state_options state) -> bool {
    if (!append_complex_field_char_run(paragraph, "begin", state, true)) {
        return false;
    }

    for (const auto &fragment : fragments) {
        if (!append_complex_field_instruction_fragment(paragraph, fragment)) {
            return false;
        }
    }

    return append_complex_field_char_run(paragraph, "separate") &&
           append_complex_field_result_run(paragraph, result_text) &&
           append_complex_field_char_run(paragraph, "end");
}

auto first_field_instruction_token(std::string_view instruction) -> std::string {
    const auto trimmed = trimmed_field_instruction(instruction);
    std::string token;
    for (const auto character : trimmed) {
        if (std::isspace(static_cast<unsigned char>(character)) != 0) {
            break;
        }
        token.push_back(static_cast<char>(
            std::toupper(static_cast<unsigned char>(character))));
    }
    return token;
}

auto field_kind_from_instruction(std::string_view instruction)
    -> featherdoc::field_kind {
    const auto token = first_field_instruction_token(instruction);
    if (token == "PAGE") {
        return featherdoc::field_kind::page;
    }
    if (token == "NUMPAGES") {
        return featherdoc::field_kind::total_pages;
    }
    if (token == "TOC") {
        return featherdoc::field_kind::table_of_contents;
    }
    if (token == "REF") {
        return featherdoc::field_kind::reference;
    }
    if (token == "PAGEREF") {
        return featherdoc::field_kind::page_reference;
    }
    if (token == "STYLEREF") {
        return featherdoc::field_kind::style_reference;
    }
    if (token == "DOCPROPERTY") {
        return featherdoc::field_kind::document_property;
    }
    if (token == "DATE") {
        return featherdoc::field_kind::date;
    }
    if (token == "HYPERLINK") {
        return featherdoc::field_kind::hyperlink;
    }
    if (token == "SEQ") {
        return featherdoc::field_kind::sequence;
    }
    if (token == "INDEX") {
        return featherdoc::field_kind::index;
    }
    if (token == "XE") {
        return featherdoc::field_kind::index_entry;
    }
    return featherdoc::field_kind::custom;
}

auto field_attribute_is_on(pugi::xml_node field, const char *attribute_name)
    -> bool {
    const auto value = std::string_view{field.attribute(attribute_name).value()};
    return value == "1" || value == "true" || value == "on";
}

void collect_replaceable_field_nodes_in_order(pugi::xml_node node,
                                              std::vector<pugi::xml_node> &fields) {
    for (auto current = node.first_child(); current != pugi::xml_node{};) {
        const auto name = std::string_view{current.name()};
        auto descend_into_children = true;
        if (name == "w:fldSimple") {
            fields.push_back(current);
            descend_into_children = false;
        } else if (name == "w:r") {
            for (const auto marker : current.children("w:fldChar")) {
                if (std::string_view{marker.attribute("w:fldCharType").value()} ==
                    "begin") {
                    fields.push_back({});
                }
            }
            descend_into_children = false;
        }
        current = featherdoc::detail::next_xml_node_preorder(
            node, current, descend_into_children);
    }
}

auto summarize_field(pugi::xml_node field, std::size_t index,
                     std::size_t depth = 0U) -> featherdoc::field_summary {
    featherdoc::field_summary summary;
    summary.index = index;
    summary.depth = depth;
    summary.instruction = field.attribute("w:instr").value();
    summary.kind = field_kind_from_instruction(summary.instruction);
    summary.result_text = featherdoc::detail::collect_plain_text_from_xml(field);
    summary.dirty = field_attribute_is_on(field, "w:dirty");
    summary.locked = field_attribute_is_on(field, "w:fldLock");
    return summary;
}

struct active_complex_field_summary {
    std::size_t summary_index{};
    bool in_result{false};
};

void append_complex_field_text(
    pugi::xml_node child, std::vector<featherdoc::field_summary> &summaries,
    const std::vector<active_complex_field_summary> &stack) {
    if (stack.empty()) {
        return;
    }

    const auto &active = stack.back();
    auto &summary = summaries[active.summary_index];
    if (!active.in_result) {
        if (std::string_view{child.name()} == "w:instrText") {
            summary.instruction += child.text().get();
        }
    } else if (const auto text = featherdoc::detail::plain_text_fragment(child)) {
        summary.result_text += *text;
    }
}

void collect_field_summaries_in_order(
    pugi::xml_node node, std::vector<featherdoc::field_summary> &summaries,
    std::vector<active_complex_field_summary> &stack) {
    for (auto current = node.first_child(); current != pugi::xml_node{};) {
        const auto name = std::string_view{current.name()};
        auto descend_into_children = true;
        if (name == "w:fldSimple") {
            summaries.push_back(
                summarize_field(current, summaries.size(), stack.size()));
            descend_into_children = false;
        } else if (name == "w:r") {
            for (const auto child : current.children()) {
                if (std::string_view{child.name()} != "w:fldChar") {
                    append_complex_field_text(child, summaries, stack);
                    continue;
                }
                const auto field_char_type =
                    std::string_view{child.attribute("w:fldCharType").value()};
                if (field_char_type == "begin") {
                    featherdoc::field_summary summary;
                    summary.index = summaries.size();
                    summary.complex = true;
                    summary.depth = stack.size();
                    summary.dirty = field_attribute_is_on(child, "w:dirty");
                    summary.locked = field_attribute_is_on(child, "w:fldLock");
                    summaries.push_back(std::move(summary));
                    stack.push_back({summaries.size() - 1U, false});
                } else if (field_char_type == "separate") {
                    if (!stack.empty()) {
                        stack.back().in_result = true;
                    }
                } else if (field_char_type == "end") {
                    if (!stack.empty()) {
                        stack.pop_back();
                    }
                }
            }
            descend_into_children = false;
        }
        current = featherdoc::detail::next_xml_node_preorder(
            node, current, descend_into_children);
    }
}

auto summarize_fields_in_part(featherdoc::document_error_info &last_error_info,
                              pugi::xml_document &document)
    -> std::vector<featherdoc::field_summary> {
    std::vector<featherdoc::field_summary> summaries;
    std::vector<active_complex_field_summary> stack;
    collect_field_summaries_in_order(document, summaries, stack);
    for (std::size_t index = 0U; index < summaries.size(); ++index) {
        summaries[index].index = index;
        summaries[index].kind = field_kind_from_instruction(summaries[index].instruction);
    }

    last_error_info.clear();
    return summaries;
}

auto append_field_to_part(featherdoc::document_error_info &last_error_info,
                          pugi::xml_document &document,
                          std::string_view entry_name,
                          std::string_view instruction,
                          std::string_view result_text,
                          featherdoc::field_state_options state) -> bool {
    if (trimmed_field_instruction(instruction).empty()) {
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::invalid_argument),
                       "field instruction must not be empty",
                       std::string{entry_name});
        return false;
    }

    const auto container = template_part_block_container(document);
    if (container == pugi::xml_node{}) {
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::invalid_argument),
                       "template part does not contain a supported block container",
                       std::string{entry_name});
        return false;
    }

    field_append_guard pending(container);
    const auto paragraph = pending.node();
    if (paragraph == pugi::xml_node{} ||
        !append_simple_field_run(paragraph, instruction, result_text, state)) {
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::io_error),
                       "failed to append field to template part",
                       std::string{entry_name});
        return false;
    }

    pending.commit();
    last_error_info.clear();
    return true;
}

auto append_complex_field_to_part(
    featherdoc::document_error_info &last_error_info, pugi::xml_document &document,
    std::string_view entry_name,
    std::span<const featherdoc::complex_field_instruction_fragment> fragments,
    std::string_view result_text, featherdoc::complex_field_options options) -> bool {
    if (fragments.empty()) {
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::invalid_argument),
                       "complex field instruction must not be empty",
                       std::string{entry_name});
        return false;
    }

    const auto has_instruction = std::any_of(
        fragments.begin(), fragments.end(), fragment_contains_instruction);
    if (!has_instruction) {
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::invalid_argument),
                       "complex field instruction must not be empty",
                       std::string{entry_name});
        return false;
    }
    for (const auto &fragment : fragments) {
        if (fragment.kind ==
                featherdoc::complex_field_instruction_fragment_kind::nested_field &&
            trimmed_field_instruction(fragment.instruction).empty()) {
            set_last_error(last_error_info,
                           std::make_error_code(std::errc::invalid_argument),
                           "nested field instruction must not be empty",
                           std::string{entry_name});
            return false;
        }
    }

    const auto container = template_part_block_container(document);
    if (container == pugi::xml_node{}) {
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::invalid_argument),
                       "template part does not contain a supported block container",
                       std::string{entry_name});
        return false;
    }

    field_append_guard pending(container);
    const auto paragraph = pending.node();
    if (paragraph == pugi::xml_node{} ||
        !append_complex_field_sequence(paragraph, fragments, result_text,
                                       options.state)) {
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::io_error),
                       "failed to append complex field to template part",
                       std::string{entry_name});
        return false;
    }

    pending.commit();
    last_error_info.clear();
    return true;
}

auto replace_field_in_part(featherdoc::document_error_info &last_error_info,
                           pugi::xml_document &document,
                           std::string_view entry_name,
                           std::size_t field_index,
                           std::string_view instruction,
                           std::string_view result_text) -> bool {
    if (trimmed_field_instruction(instruction).empty()) {
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::invalid_argument),
                       "field instruction must not be empty",
                       std::string{entry_name});
        return false;
    }

    std::vector<pugi::xml_node> field_nodes;
    collect_replaceable_field_nodes_in_order(document, field_nodes);
    if (field_index >= field_nodes.size()) {
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::invalid_argument),
                       "field index is out of range",
                       std::string{entry_name});
        return false;
    }

    auto field = field_nodes[field_index];
    if (field == pugi::xml_node{}) {
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::invalid_argument),
                       "field index refers to a complex field",
                       std::string{entry_name});
        return false;
    }
    const auto previous_last = field.last_child();
    if (!append_field_result_run(field, result_text)) {
        if (field.last_child() != previous_last) {
            (void)field.remove_child(field.last_child());
        }
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::io_error),
                       "failed to rewrite field result text",
                       std::string{entry_name});
        return false;
    }
    const auto replacement = field.last_child();
    if (!featherdoc::detail::checked_set_xml_attribute_value(
            field, "w:instr", instruction)) {
        (void)field.remove_child(replacement);
        set_last_error(last_error_info,
                       std::make_error_code(std::errc::io_error),
                       "failed to rewrite field instruction",
                       std::string{entry_name});
        return false;
    }
    while (field.first_child() != replacement) {
        (void)field.remove_child(field.first_child());
    }

    last_error_info.clear();
    return true;
}

#include "document_template_field_instruction_helpers.inc"

