/*
 * Copyright (C) 2025 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <optional>
#include <string>
#include <vector>

#include "perfetto/protozero/scattered_heap_buffer.h"
#include "protos/third_party/android/frameworks/base/proto/tracing/winscope/server/windowmanagerservice.pbzero.h"
#include "protos/third_party/android/frameworks/base/proto/tracing/winscope/windowmanager.pbzero.h"
#include "src/trace_processor/containers/string_pool.h"
#include "src/trace_processor/plugins/winscope_importer/test/windowmanager_sample_protos_v1.h"
#include "src/trace_processor/plugins/winscope_importer/test/windowmanager_test_utils.h"
#include "src/trace_processor/plugins/winscope_importer/windowmanager_hierarchy_walker.h"
#include "src/trace_processor/plugins/winscope_importer/windowmanager_proto_clone.h"
#include "src/trace_processor/plugins/winscope_importer/windowmanager_walk_strategy.h"
#include "test/gtest_and_gmock.h"

namespace perfetto::trace_processor::winscope::test {

class WindowManagerHierarchyWalkerTest : public ::testing::Test {
 protected:
  WindowManagerHierarchyWalker::ExtractResult ExtractWindowContainersV1(
      const std::string& blob) {
    DfsWalkStrategy strategy;
    return ExtractWindowContainers(&walker_, strategy, blob);
  }

  void CheckExtractedWindowContainersV1(
      const std::string& blob,
      const std::vector<ExpectedWindowContainer>& expected) {
    DfsWalkStrategy strategy;
    CheckExtractedWindowContainers(pool_, &walker_, strategy, blob, expected);
  }

  StringPool pool_;
  WindowManagerHierarchyWalker walker_{&pool_};
};

TEST_F(WindowManagerHierarchyWalkerTest, EmptyHierarchy) {
  EXPECT_TRUE(
      ExtractWindowContainersV1(WindowManagerSampleProtosV1::EmptyHierarchy())
          .has_parse_error);
}

// Hierarchy:
// RootWindowContainerProto
TEST_F(WindowManagerHierarchyWalkerTest, HierarchyWithRootOnly) {
  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithRootOnly(), expected);
}

// Hierarchy:
// RootWindowContainerProto -> WindowContainerProto -> WindowContainerProto
TEST_F(WindowManagerHierarchyWalkerTest, HierarchyWithWindowContainerProto) {
  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"child - WindowContainer", 2, 1, 0, false, std::nullopt,
       "WindowContainer", std::nullopt},
      {"grandchild - WindowContainer", 3, 2, 0, false, std::nullopt,
       "WindowContainer", std::nullopt},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithWindowContainer(), expected);
}

// Hierarchy:
// RootWindowContainerProto -> DisplayContentProto -> WindowStateProto ->
// WindowContainerProto
TEST_F(WindowManagerHierarchyWalkerTest,
       HierarchyWithDisplayContentProtoAndWindowStateProto) {
  WindowManagerHierarchyWalker::ExtractedRect expectedRectDisplayContent{
      0, 0, 10, 20, 1, 0, false, std::nullopt};

  WindowManagerHierarchyWalker::ExtractedRect expectedRectWindowState{
      5, 6, 10, 20, 1, 1, true, 0.5};

  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"child - DisplayContent", 2, 1, 0, false, expectedRectDisplayContent,
       "DisplayContent", std::nullopt},
      {"grandchild - WindowState", 3, 2, 0, true, expectedRectWindowState,
       "WindowState", std::nullopt},
      {"grandgrandchild - WindowContainer", 4, 3, 0, false, std::nullopt,
       "WindowContainer", std::nullopt},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithDisplayContentAndWindowState(),
      expected);
}

// Hierarchy:
// RootWindowContainerProto -> DisplayAreaProto -> WindowContainerProto
TEST_F(WindowManagerHierarchyWalkerTest, HierarchyWithDisplayAreaProto) {
  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"child - DisplayArea", 2, 1, 0, false, std::nullopt, "DisplayArea",
       std::nullopt},
      {"grandchild - WindowContainer", 3, 2, 0, false, std::nullopt,
       "WindowContainer", std::nullopt},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithDisplayArea(), expected);
}

// Hierarchy:
// RootWindowContainerProto -> TaskProto -> WindowContainerProto
TEST_F(WindowManagerHierarchyWalkerTest, HierarchyWithTaskProto) {
  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"child - Task", 2, 1, 0, false, std::nullopt, "Task", std::nullopt},
      {"grandchild - WindowContainer", 3, 2, 0, false, std::nullopt,
       "WindowContainer", std::nullopt},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithTask(), expected);
}

// Hierarchy:
// RootWindowContainerProto -> ActivityRecordProto -> WindowContainerProto
TEST_F(WindowManagerHierarchyWalkerTest, HierarchyWithActivityRecordProto) {
  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"child - ActivityRecord", 2, 1, 0, false, std::nullopt, "Activity",
       std::nullopt},
      {"grandchild - WindowContainer", 3, 2, 0, false, std::nullopt,
       "WindowContainer", std::nullopt},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithActivityRecord(), expected);
}

// Hierarchy:
// RootWindowContainerProto -> WindowTokenProto -> WindowContainerProto
TEST_F(WindowManagerHierarchyWalkerTest, HierarchyWithWindowTokenProto) {
  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"0x02", 2, 1, 0, false, std::nullopt, "WindowToken", std::nullopt},
      {"grandchild - WindowContainer", 3, 2, 0, false, std::nullopt,
       "WindowContainer", std::nullopt},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithWindowToken(), expected);
}

// Hierarchy:
// RootWindowContainerProto -> TaskFragmentProto -> WindowContainerProto
TEST_F(WindowManagerHierarchyWalkerTest, HierarchyWithTaskFragmentProto) {
  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"child - TaskFragment", 2, 1, 0, false, std::nullopt, "TaskFragment",
       std::nullopt},
      {"grandchild - WindowContainer", 3, 2, 0, false, std::nullopt,
       "WindowContainer", std::nullopt},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithTaskFragment(), expected);
}

// Hierarchy:
//
//           RootWindowContainerProto
//               │              │
//               │              │
//               ▼              ▼
// WindowContainerProto     WindowContainerProto
TEST_F(WindowManagerHierarchyWalkerTest, HierarchyWithSiblings) {
  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"child - WindowContainer1", 2, 1, 0, false, std::nullopt,
       "WindowContainer", std::nullopt},
      {"child - WindowContainer2", 3, 1, 1, false, std::nullopt,
       "WindowContainer", std::nullopt},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithSiblings(), expected);
}

TEST_F(WindowManagerHierarchyWalkerTest, InvalidWindowContainerChildProto) {
  auto result = ExtractWindowContainersV1(
      WindowManagerSampleProtosV1::InvalidWindowContainerChildProto());
  EXPECT_TRUE(result.has_parse_error);
  CheckWindowContainers(pool_, result.window_containers,
                        {
                            {"root", 1, std::nullopt, std::nullopt, false,
                             std::nullopt, "RootWindowContainer", std::nullopt},
                        });
}

TEST_F(WindowManagerHierarchyWalkerTest, TaskNameOverride) {
  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"child - Task", 2, 1, 0, false, std::nullopt, "Task", "3(MockTask)"},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithTaskIdAndName(), expected);
}

TEST_F(WindowManagerHierarchyWalkerTest, TaskWindowContainerFallback) {
  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"child - Task", 2, 1, 0, false, std::nullopt, "Task", std::nullopt},
      {"grandchild - WindowContainer", 3, 2, 0, false, std::nullopt,
       "WindowContainer", std::nullopt},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithTaskContainerFallback(),
      expected);
}

TEST_F(WindowManagerHierarchyWalkerTest, WindowStateNameOverrides) {
  WindowManagerHierarchyWalker::ExtractedRect expectedRectWindowState1{
      0, 0, 0, 0, -1, 0, false, 0};
  WindowManagerHierarchyWalker::ExtractedRect expectedRectWindowState2{
      0, 0, 0, 0, -1, 1, false, 0};

  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"Starting state - WindowState", 2, 1, 0, false, expectedRectWindowState1,
       "WindowState", "state - WindowState"},
      {"Waiting For Debugger: state - WindowState", 3, 1, 1, false,
       expectedRectWindowState2, "WindowState", "state - WindowState"},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithWindowStateNameOverrides(),
      expected);
}

TEST_F(WindowManagerHierarchyWalkerTest,
       ReusesWalkerAcrossCallsWithoutLeakingRectState) {
  auto first_result = ExtractWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithDisplayContentAndWindowState());
  EXPECT_FALSE(first_result.has_parse_error);

  WindowManagerHierarchyWalker::ExtractedRect expectedRectWindowState1{
      0, 0, 0, 0, -1, 0, false, 0};
  WindowManagerHierarchyWalker::ExtractedRect expectedRectWindowState2{
      0, 0, 0, 0, -1, 1, false, 0};

  std::vector<ExpectedWindowContainer> expected = {
      {"root", 1, std::nullopt, std::nullopt, false, std::nullopt,
       "RootWindowContainer", std::nullopt},
      {"Starting state - WindowState", 2, 1, 0, false, expectedRectWindowState1,
       "WindowState", "state - WindowState"},
      {"Waiting For Debugger: state - WindowState", 3, 1, 1, false,
       expectedRectWindowState2, "WindowState", "state - WindowState"},
  };
  CheckExtractedWindowContainersV1(
      WindowManagerSampleProtosV1::HierarchyWithWindowStateNameOverrides(),
      expected);
}

TEST_F(WindowManagerHierarchyWalkerTest, EntryPrunesNestedAndFlatHierarchy) {
  protozero::HeapBuffered<
      com::android::internal::pbzero::WindowManagerTraceEntry>
      src;
  src->set_elapsed_realtime_nanos(10);
  auto* service = src->set_window_manager_service();
  service->set_focused_display_id(7);
  service->set_version(2);
  auto* root_wc = service->set_root_window_container()->set_window_container();
  root_wc->set_visible(true);
  root_wc->add_children()->set_window_container()->set_visible(true);
  auto* flat_child = service->add_window_containers();
  flat_child->set_token(2);
  flat_child->set_window_container()->set_visible(true);
  service->add_window_containers()->set_token(3);
  std::string bytes = src.SerializeAsString();

  auto pruned = windowmanager_proto_clone::CloneEntryProtoPruningChildren(
      com::android::internal::pbzero::WindowManagerTraceEntry::Decoder(bytes));

  com::android::internal::pbzero::WindowManagerTraceEntry::Decoder entry(
      pruned.data(), pruned.size());
  EXPECT_EQ(entry.elapsed_realtime_nanos(), 10u);
  com::android::internal::pbzero::WindowManagerServiceDumpProto::Decoder dst(
      entry.window_manager_service());
  EXPECT_FALSE(dst.has_root_window_container());
  EXPECT_FALSE(dst.has_window_containers());
  EXPECT_EQ(dst.focused_display_id(), 7);
  EXPECT_EQ(dst.version(), 2);
}

}  // namespace perfetto::trace_processor::winscope::test
