cmake_minimum_required(VERSION 3.19)
project(cfts_cuda_mc LANGUAGES CXX CUDA)

# ========== 基础设置 ==========
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# CUDA 设置
set(CMAKE_CUDA_STANDARD 14)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql Concurrent)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Core)

qt_standard_project_setup()
# ========== CUDA ==========
find_package(CUDAToolkit REQUIRED)
# ========== OpenCV ==========
find_package(OpenCV REQUIRED)


set(TENSORRT_ROOT "D:/soft/cuda/cuda12/TensorRT-10.10.0.31")
set(CUDA_ROOT "C:/Program Files/NVIDIA GPU Computing Toolkit/CUDA/v12.8")
set(OPENCV_ROOT "D:/alllib/opencv/build")
set(ITEK_ROOT "C:/Program Files/I-TEK OptoElectronics/IKapLibrary")


set(SOURCES
    main.cpp
    mainwindow.cpp
    src/DatabaseManager.cpp
    src/FormatConvert.cpp
    src/GeneralGrab.cpp
    src/GeneralGrabWithGrabber.cpp
    src/ImageAlgorithm.cpp
    src/ImageConvert.cpp
    src/loggerfunc.cpp
    src/loggerworker.cpp
    src/VideoFunc.cpp
    src/calibrator.cpp
    src/infer.cpp
    src/postprocess.cu
    src/preprocess.cu
    src/SAHI.cpp
    src/switchbutton.cpp
    src/clickable.cpp
    src/cameramanager.cpp
    src/cameraworker.cpp
    src/ConfigureCamera.cpp
    src/imagesaver.cpp
    src/algomanager.cpp
    src/yoloclassify.cpp
)

set(HEADERS
    mainwindow.h
    include/DatabaseManager.h
    include/FormatConvert.h
    include/GeneralGrab.h
    include/GeneralGrabWithGrabber.h
    include/ImageAlgorithm.h
    include/ImageConvert.h
    include/ItkCamera.h
    include/loggerfunc.h
    include/loggerworker.h
    include/VideoFunc.h
    include/calibrator.h
    include/config.h
    include/global.h
    include/infer.h
    include/postprocess.h
    include/preprocess.h
    include/public.h
    include/SAHI.h
    include/types.h
    include/utils.h
    include/switchbutton.h
    include/clickable.h
    include/cameramanager.h
    include/cameraworker.h
    include/ConfigureCamera.h
    include/imagesaver.h
    include/algomanager.h
    include/yoloclassify.h
)

qt_add_executable(cfts_cuda_mc
    WIN32 MACOSX_BUNDLE
    mainwindow.ui
    ${SOURCES}
    ${HEADERS}
    logindialog.h logindialog.cpp logindialog.ui
    usermanagewidget.h usermanagewidget.cpp usermanagewidget.ui


)

target_include_directories(cfts_cuda_mc
    PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
            ${CMAKE_CURRENT_SOURCE_DIR}/detect/include
            ${TENSORRT_ROOT}/include
            ${CUDA_ROOT}/include
            ${ITEK_ROOT}/Include
            $ENV{HALCONROOT}/include
            $ENV{HALCONROOT}/include/halconcpp
            $ENV{HALCONROOT}/include/hdevengine
)

target_link_directories(cfts_cuda_mc
    PRIVATE
            ${TENSORRT_ROOT}/lib
            ${CUDA_ROOT}/lib/x64
            # ${OPENCV_ROOT}/x64/vc16/lib
            ${ITEK_ROOT}/Lib/x64
            $ENV{HALCONROOT}/lib/$ENV{HALCONARCH}
)

target_link_libraries(cfts_cuda_mc
    PRIVATE
            Qt6::Core
            Qt6::Widgets
            Qt6::Sql
            Qt6::Concurrent
            # CUDA
            CUDA::cudart
            # TensorRT
            nvinfer_10
            nvinfer_dispatch_10
            nvinfer_lean_10
            nvinfer_plugin_10
            nvinfer_vc_plugin_10
            nvonnxparser_10
            # OpenCV
            ${OpenCV_LIBS}
            # ITEK
            IKapC
            IKapBoard
            #halcon
            halcon
            halconcpp
            hdevenginecpp
)
target_link_libraries(cfts_cuda_mc PRIVATE Qt6::Core)
target_link_libraries(cfts_cuda_mc PRIVATE Qt6::Core)
target_link_libraries(cfts_cuda_mc PRIVATE Qt6::Core)
target_link_libraries(cfts_cuda_mc PRIVATE Qt6::Core)


qt_add_resources(cfts_cuda_mc app_resources
    PREFIX "/"
    FILES
        icons/connect.png
        icons/disconnect.png
        icons/find.png
        icons/pic.png
        icons/start.png
        icons/stop.png
        icons/video.png
        icons/company.png
        icons/setting.png
        icons/manage.png
)

include(GNUInstallDirs)

install(TARGETS cfts_cuda_mc
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET cfts_cuda_mc
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
