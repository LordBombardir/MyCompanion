add_rules("mode.debug", "mode.release")

add_repositories("levimc-repo https://github.com/LiteLDev/xmake-repo.git")

add_requires("levilamina 26.60.14", {configs = {target_type = get_config("target_type")}})

add_requires("levibuildscript")

if not has_config("vs_runtime") then
    set_runtimes("MD")
end

option("target_type")
    set_default("server")
    set_showmenu(true)
    set_values("server", "client")
option_end()

-- Follows LiteLDev/LeviLamina's src/<side>/<platform>/companion/ layout.
local function source_roots(base)
    local side     = get_config("target_type") or "server"
    local platform = get_config("plat") or "windows"
    local roots    = {}
    for _, side_dir in ipairs({"common", side}) do
        for _, platform_dir in ipairs({"common", platform}) do
            local root = base .. "/" .. side_dir .. "/" .. platform_dir
            if os.isdir(root) then
                table.insert(roots, root)
            end
        end
    end
    return roots
end

target("MyCompanion")
    add_rules("@levibuildscript/linkrule")
    add_rules("@levibuildscript/modpacker")

    if is_plat("windows") then
        add_defines("NOMINMAX", "UNICODE")
        set_exceptions("none") -- To avoid conflicts with /EHa.
        add_cxflags("/EHa", "/utf-8", "/W4", "/w44265", "/w44289", "/w44296", "/w45263", "/w44738", "/w45204")
        add_cxflags(
            "/EHs",
            "-Wno-microsoft-cast",
            "-Wno-invalid-offsetof",
            "-Wno-c++2b-extensions",
            "-Wno-microsoft-include",
            "-Wno-overloaded-virtual",
            "-Wno-ignored-qualifiers",
            "-Wno-missing-field-initializers",
            "-Wno-potentially-evaluated-expression",
            "-Wno-pragma-system-header-outside-header",
            {tools = {"clang_cl"}}
        )
        set_toolchains("clang-cl")
    end

    add_packages("levilamina")

    set_kind("shared")
    set_symbols("debug")

    -- Prelink receives every object on its Windows command line. Xmake normally
    -- appends target/platform/arch/mode; use a shorter, explicit variant layout.
    local variant = get_config("target_type") == "client" and "c" or "s"
    local mode = get_config("mode") or "release"
    local mode_dir = mode == "release" and "r" or (mode == "debug" and "d" or mode)
    set_objectdir(path.join("$(builddir)", "o" .. variant .. mode_dir, "$(arch)"))
    set_policy("build.intermediate_directory", false)
    set_targetdir(path.join("$(builddir)", "$(plat)", "$(arch)", "$(mode)"))

    set_languages("c++20")
    add_defines("_HAS_CXX23=1")
    add_defines("MYCOMPANION_EXPORT")

    for _, root in ipairs(source_roots("src")) do
        add_includedirs(root)
        add_headerfiles(root .. "/**.h")
        add_files(root .. "/**.cpp")
    end

    after_build(function (target)
        local srcBase = path.join(os.projectdir(), "src", "common", "common", "companion")
        local binDir = path.join(os.projectdir(), "bin")
        local libDir = path.join(binDir, "lib")
        local includeDir = path.join(binDir, "include", "companion")
        local libFile = path.join(target:targetdir(), target:name() .. ".lib")

        if os.isfile(libFile) then
            os.mkdir(libDir)
            os.cp(libFile, path.join(libDir, target:name() .. ".lib"))
        end

        if os.isdir(includeDir) then
            os.rm(includeDir)
        end

        os.mkdir(path.join(includeDir, "api"))
        os.mkdir(path.join(includeDir, "component", "types"))
        os.mkdir(path.join(includeDir, "component", "structs"))
        os.mkdir(path.join(includeDir, "component", "util"))

        os.cp(path.join(srcBase, "api", "*.h"), path.join(includeDir, "api"))
        os.cp(path.join(srcBase, "component", "*.h"), path.join(includeDir, "component"))
        os.cp(path.join(srcBase, "component", "types", "*.h"), path.join(includeDir, "component", "types"))
        os.cp(path.join(srcBase, "component", "structs", "*.h"), path.join(includeDir, "component", "structs"))
        os.cp(path.join(srcBase, "component", "util", "NbtUtils.h"), path.join(includeDir, "component", "util"))
    end)
