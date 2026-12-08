<img width="359" height="367" alt="image" src="https://github.com/user-attachments/assets/3ed73283-8653-4946-9288-168903484a80" />



# What Nelson is

Nelson is a C++ framework for native desktop applications: it gives you a window, a main loop and tools for your application's logic, and you write only what your app does. The UI is built with Dear ImGui; everything compiles into a single .exe with no DLLs.

# Framework structure:

• Window and loop: opening, redrawing, VSync, OnDemand mode.

• Layers: the building blocks of your app (screens, panels).

• Logic: Undo/Redo, actions with keyboard shortcuts, timers, messages between layers, background tasks.

• Services: automatically saved settings, JSON files, native file dialogs, clipboard, links, logging.

# Creating a new project

A new project is created from the template with four commands; the app's name is the folder's name.

#-------------------------------------
```
git clone --recursive https://github.com/Darian-Raul-Caliman/nelson-app-template.git MyApp
cd MyApp
git remote remove origin
GenerateProjects.bat
```
#-------------------------------------

Then open MyApp.sln in Visual Studio 2022 and press F5.

• --recursive also fetches Nelson (a git submodule) with all its libraries.

• git remote remove origin detaches your project from the template; you can then push it to your own repository.

• GenerateProjects.bat runs Premake and creates the Visual Studio solution.

# Structure of an application

A Nelson app has two parts: the CreateApplication function, which configures the app, and one or more layers, which hold the logic. The smallest complete app:

#-------------------------------------
```
#include "Nelson/Nelson.h"
using namespace Nelson;
using namespace ImGui;

class MainLayer : public Layer
{
public:
    void OnUIRender() override
    {
        Begin("Hello");
        Text("Clicked %d times", m_Clicks);
        if (Button("Click me"))
            m_Clicks++;
        End();
    }

private:
    int m_Clicks = 0;
};

Application* Nelson::CreateApplication()
{

    ApplicationSpecification spec;
    spec.Name = NS_APP_NAME;      // the folder's name, set by the template
    spec.Width = 1280;
    spec.Height = 720;
    Application* app = new Application(spec);
    app->PushLayer<MainLayer>();
    return app;
}
```
#-------------------------------------

You don't write main: Nelson already has one, calls CreateApplication, then starts the loop.

# Layers

A layer is a class that inherits from Layer and overrides only the functions it needs:

| Function  | When it's called | What it's for  |
| ------------- | ------------- | ------------- |
| OnAttach()  | once, when the layer enters the app  | setup: register actions, start timers, subscribe to messages  |
| OnUpdate(Timestep ts)  | every frame, before the UI  | time-based logic; ts = seconds since the previous frame  |
| OnUIRender()  | every frame  | the UI: windows, buttons, drawing  |
| OnEvent(Event& e)  | for every event not handled earlier  | keys or mouse handled by hand  |
| OnCloseRequested()  | when the user wants to close the app  | return false to stop it (unsaved changes)  |
| OnDetach()  | once, before the layer is deleted  | cleanup: unregister actions, stop timers  |

Every frame runs in the same order:
1.  layer changes requested in the previous frame are applied;
2.  background task results and deferred messages are delivered;
3.  expired timers fire;
4.  OnUpdate on every layer;
5.  the menu bar, then OnUIRender on every layer;
6.  drawing to the screen and reading input (in OnDemand mode the app may sleep here).

# Multiple layers and screens
You can have any number of layers at once; each draws its own windows. For screens (start → editor → settings), each screen is a layer and you switch with ReplaceLayer:

Application::Get().ReplaceLayer<EditorLayer>(this);   // remove this layer, add EditorLayer
Application::Get().PushLayer<SettingsLayer>();        // add a layer on top
Application::Get().PopLayer(this);                    // remove this layer

Changes requested during a frame are applied at the start of the next one, so it's safe to call them from a button. The removed layer gets OnDetach and is deleted: everything it held in members is gone.

# UI and the menu bar

The UI is written with Dear ImGui in OnUIRender and is redrawn every frame from the app's current state ("immediate mode"). You don't create buttons once and keep them: you write them every frame, and a button returns true in the frame it was clicked.

#--------------------------------------------
```
void OnUIRender() override
{
    Begin("Settings");                     // a window; every Begin has an End

    InputText("Name", m_Name, sizeof(m_Name));
    SliderFloat("Volume", &m_Volume, 0.0f, 1.0f);
    Checkbox("Dark mode", &m_Dark);

    if (Button("Save"))
        Save();
    SameLine();                            // next item on the same row
    if (Button("Cancel"))
        Reset();

    End();
}
```
#--------------------------------------------

The most used widgets: Text, Button, InputText, InputInt, SliderFloat, Checkbox, ColorEdit3, Combo, BeginTable, BeginChild, ProgressBar, Separator, SameLine.

To see the full list with examples, call ShowDemoWindow() from a layer.
Two ImGui rules:

• Labels are also identifiers. Two "OK" buttons in the same window get mixed up; write "OK##save" and "OK##delete" (anything after ## is not shown).

• Edited variables (m_Name, m_Volume) are layer members, not local variables: otherwise they'd be lost by the next frame.


# Menu bar

The top menu is defined once, in CreateApplication. Without a callback, Nelson shows a default menu with File → Exit. For menu items tied to shortcuts, use ActionRegistry::MenuItem (see Logic modules).

# Fixed layout

With spec.EnableDockspace = false, windows can no longer be docked. For a layout the user can't move, position the window yourself before Begin
#--------------------------------------------
```
ImGuiViewport* vp = GetMainViewport();
SetNextWindowPos(vp->WorkPos);
SetNextWindowSize(vp->WorkSize);
Begin("Editor", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);

```
#--------------------------------------------

# Input and events

For keyboard shortcuts use ActionRegistry; the manual input below is for special cases (a game, a drawing tool, a key held down).

You can ask at any time which keys or buttons are pressed right now, for example in OnUpdate:

#--------------------------------------------
```
void OnUpdate(Timestep ts) override
{
    if (Input::IsKeyPressed(Key::Right))
        m_X += 200.0f * ts;               // 200 pixels per second, whatever the FPS

    if (Input::IsMouseButtonPressed(Mouse::ButtonLeft))
        { auto [x, y] = Input::GetMousePosition(); PaintAt(x, y); }
}
```
#--------------------------------------------

# Events: OnEvent

For things that happen once (a key press, a wheel scroll), override OnEvent and use EventDispatcher:

#--------------------------------------------
```
void OnEvent(Event& e) override
{
    EventDispatcher dispatcher(e);
    dispatcher.Dispatch<KeyPressedEvent>([this](KeyPressedEvent& ev) {
        if (ev.GetKeyCode() == Key::Escape && ev.GetRepeatCount() == 0)
        {
            ClearSelection();
            return true;      // true = event handled, it won't reach other layers
        }
        return false;
    });
}

```
#--------------------------------------------


| Event  | Data | 
| ------------- | ------------- |
| KeyPressedEvent  | GetKeyCode(), GetRepeatCount() (> 0 while the key is held)  |
| KeyReleasedEvent, KeyTypedEvent  | GetKeyCode()  |
| MouseButtonPressedEvent, MouseButtonReleasedEvent  | GetMouseButton()  |
| MouseMovedEvent  | GetX(), GetY()  |
| MouseScrolledEvent  | GetXOffset(), GetYOffset()  |
| WindowResizeEvent  | GetWidth(), GetHeight()  |

An event passes through, in order: window closing, the ActionRegistry shortcuts, then the layers from top to bottom. The first one to return true stops it.
When the user is typing in a text field, check ImGui::GetIO().WantTextInput before treating a key as a command (ActionRegistry does this for you).

# Logic modules

The six modules solve problems every application runs into: undoing actions, shortcuts, doing work at a given time, communication between parts, long computations and closing safely.

| Module  | Solves | Cleanup  |
| ------------- | ------------- | ------------- |
| CommandHistory  | Undo/Redo, "unsaved changes"  | layer member, nothing to do  |
| ActionRegistry  | one action bound to a key, a menu item and a button  | Unregister in OnDetach  |
| Timer  | "in N seconds" and "every N seconds"  | Timer::Cancel in OnDetach  |
| MessageBus  | layers that talk without knowing each other  | automatic (Subscription)  |
| Async  | computations and loading without freezing the UI  | automatic (Task)  |
| Screens and closing  | switching screens, confirming on exit  | —  |

# CommandHistory: Undo/Redo

Every undoable action becomes a command with Execute (does it) and Undo (reverts it). You don't change the data directly; you go through the history:

#--------------------------------------------
```

class RenameCommand : public Command
{
public:
    RenameCommand(Document& doc, std::string newName)
        : m_Doc(doc), m_Old(doc.Name), m_New(std::move(newName)) {}
    void Execute() override { m_Doc.Name = m_New; }
    void Undo()    override { m_Doc.Name = m_Old; }
    std::string GetName() const override { return "Rename"; }
private:
    Document& m_Doc;
    std::string m_Old, m_New;
};

CommandHistory m_History;                                  // layer member

m_History.Execute<RenameCommand>(m_Doc, "Final report");   // execute + remember
m_History.Undo();
m_History.Redo();

```
#--------------------------------------------

# ActionRegistry

An action is registered once, with an id, a label, a shortcut, a function and (optionally) a condition for when it's enabled. The key, the menu and the buttons then all use the same one:

#--------------------------------------------
```

void OnAttach() override
{
    ActionRegistry::Register("file.save", "Save", { Key::S, Mod::Ctrl },
        [this] { Save(); },
        [this] { return m_History.IsDirty(); });          // greyed out when there's nothing to save
    ActionRegistry::Register("edit.undo", "Undo", { Key::Z, Mod::Ctrl },
        [this] { m_History.Undo(); }, [this] { return m_History.CanUndo(); });
}

void OnDetach() override
{
    ActionRegistry::Unregister("file.save");
    ActionRegistry::Unregister("edit.undo");
}

// anywhere in the UI:
ActionRegistry::MenuItem("file.save");     // "Save   Ctrl+S" in the menu
ActionRegistry::Button("edit.undo");       // button with the tooltip "Undo (Ctrl+Z)"

```
#--------------------------------------------

# Timer

#--------------------------------------------
```
TimerId m_Hide = Timer::After(2.0, [this] { m_Status.clear(); });   // once
TimerId m_Auto = Timer::Every(60.0, [this] { AutoSave(); });          // repeating

Timer::Cancel(m_Auto);
Timer::IsActive(m_Auto);

```
#--------------------------------------------

Timers also work in OnDemand mode: the app wakes itself up in time. Stop them in OnDetach if the lambda uses this.

MessageBus: messages between layers
A message is any struct. The sender doesn't know who's listening:

#--------------------------------------------
```
struct FileOpened { std::filesystem::path Path; };

// the sending layer
MessageBus::Publish(FileOpened{ path });   // now
MessageBus::Post(FileOpened{ path });      // at the start of the next frame

// the listening layer
Subscription m_Sub;                        // member
void OnAttach() override
{
    m_Sub = MessageBus::Subscribe<FileOpened>([this](const FileOpened& msg) {
        Load(msg.Path);
    });
}
```
#--------------------------------------------

Subscription unsubscribes by itself when the layer is deleted; m_Sub.Reset() unsubscribes earlier. Use Post when the receiver would change layers or send messages of its own.

# Async

A function runs on a background thread, and the result comes back on the main thread:

#--------------------------------------------
```
Task m_Task;                                 // member: if the layer goes away, the task is cancelled

void StartLoad()
{
    std::filesystem::path path = m_Path;     // COPY: background work doesn't touch members
    m_Task = Async::Run(
        [path](TaskContext& ctx) {           // background thread
            return ParseHugeFile(path, ctx); //   ctx.SetProgress(0..1), ctx.IsCancelled()
        },
        [this](Data data) {                  // main thread, when done
            m_Data = std::move(data);
        });
}

// in OnUIRender
if (m_Task.IsRunning())
    ProgressBar(m_Task.GetProgress());

```
#--------------------------------------------

The work function can take TaskContext& or nothing and can return a value or nothing. m_Task.Cancel() cancels it; a long computation should check ctx.IsCancelled() to stop quickly. The golden rule: the work function touches neither ImGui nor the layer's members, only the copies it received; only the completion callback may.

# Services

Settings: automatically saved settings
Every app has a settings file in the user's folder (AppData), loaded at startup and saved on exit.

# Logging

Messages show up in colour in the console in Debug and Release. {0}, {1} are replaced by the arguments. The NS_CORE_* macros belong to the engine; in your app use NS_*.

#--------------------------------------------
```
NS_INFO("Opened {0} ({1} items)", path.string(), m_Items.size());
NS_WARN("Empty file");
NS_ERROR("Error: {0}", message);
```
#--------------------------------------------
