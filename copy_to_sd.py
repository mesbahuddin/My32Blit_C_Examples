import os
import shutil
import glob

def copy_blits():
    # 1. Ask for the drive letter
    drive = input("Enter SD card drive letter (e.g., E, F, G): ").strip().upper()
    if not drive:
        print("Invalid drive letter.")
        return

    dest_dir = f"{drive}:/games"
    
    # 2. Check if the drive is accessible
    if not os.path.exists(f"{drive}:/"):
        print(f"Error: Drive {drive}: is not accessible.")
        return

    # 3. Ensure the /games directory exists
    if not os.path.exists(dest_dir):
        print(f"Creating directory: {dest_dir}")
        try:
            os.makedirs(dest_dir)
        except Exception as e:
            print(f"Failed to create directory: {e}")
            return

    # 4. Find all .blit files in each project's own build/ subdirectory
    current_script_dir = os.path.dirname(os.path.abspath(__file__))
    
    blit_files = []
    for entry in os.listdir(current_script_dir):
        project_build = os.path.join(current_script_dir, entry, "build")
        pattern = os.path.join(project_build, "*.blit")
        blit_files.extend(glob.glob(pattern))

    # Also scan My32Blit_Doom
    doom_build = os.path.join(current_script_dir, "..", "My32Blit_Doom", "build")
    blit_files.extend(glob.glob(os.path.join(doom_build, "*.blit")))

    if not blit_files:
        print("No .blit files found. Looked in each project's build/ subdirectory.")
        return

    print(f"Found {len(blit_files)} files. Copying to {dest_dir}...")

    # 5. Copy the files
    for src in blit_files:
        filename = os.path.basename(src)
        dst = os.path.join(dest_dir, filename)
        try:
            shutil.copy2(src, dst)
            print(f"  [OK] {filename}")
        except Exception as e:
            print(f"  [ERROR] Could not copy {filename}: {e}")

    print("\nDone! Eject your SD card safely.")

if __name__ == "__main__":
    copy_blits()
